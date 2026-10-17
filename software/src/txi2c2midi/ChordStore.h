#pragma once

#include <stddef.h>
#include <stdint.h>

#include "../ii/compact.h"

namespace txi2c2midi {

// App-owned I2C2MIDI chord definitions. Notes stay ordered and octave-aware so
// later transformations do not have to reconstruct a chord from pitch classes.
class ChordStore {
 public:
  static constexpr unsigned kCount = 8;
  static constexpr unsigned kMaxNotes = 8;
  static constexpr unsigned kSerializedChordBytes = 1 + kMaxNotes;
  static constexpr unsigned kSerializedBytes = kCount * kSerializedChordBytes;

  struct Chord {
    int8_t notes[kMaxNotes]{};
    uint8_t count = 0;
  };

#if defined(ARDUINO_TEENSY41)
  void Reset();
#else
  void Reset() {
    for (auto& chord : chords_) chord = {};
    dirty_ = false;
  }
#endif

  // Selector 0 applies to all chords, matching upstream I2M.C.B. Bits are
  // scanned low-to-high and inserted at the front. With more than eight set
  // bits this deliberately retains the highest eight in descending order.
  bool DefineBitmap(unsigned selector, uint16_t bitmap) {
    if (selector > kCount) return false;
    Chord next;
    for (unsigned note = 0; note < 16; ++note) {
      if (!(bitmap & (uint16_t{1} << note))) continue;
      const unsigned limit = next.count < kMaxNotes ? next.count : kMaxNotes - 1;
      for (unsigned index = limit; index; --index)
        next.notes[index] = next.notes[index - 1];
      next.notes[0] = int8_t(note);
      if (next.count < kMaxNotes) ++next.count;
    }
    const unsigned first = selector ? selector - 1 : 0;
    const unsigned end = selector ? selector : kCount;
    for (unsigned chord = first; chord < end; ++chord) chords_[chord] = next;
    dirty_ = true;
    return true;
  }

  bool ApplyWire(const pc_midi_request& request) {
    return request.op == PC_MIDI_CHORD_BITMAP &&
        DefineBitmap(request.chord,request.bitmap);
  }

  bool Read(unsigned slot, Chord& out) const {
    if (slot >= kCount) return false;
    out = chords_[slot];
    return true;
  }

  // Restore accepts future octave-aware chord records, not only the initial
  // 0..15 bitmap subset. -128 remains invalid like upstream's note bounds.
  bool Restore(unsigned slot, const Chord& chord) {
    if (slot >= kCount || chord.count > kMaxNotes) return false;
    for (unsigned note = 0; note < chord.count; ++note)
      if (chord.notes[note] == INT8_MIN) return false;
    chords_[slot] = chord;
    return true;
  }

  bool PitchClassMask(unsigned slot, uint16_t& mask) const {
    if (slot >= kCount || !chords_[slot].count) return false;
    uint16_t next = 0;
    for (unsigned note = 0; note < chords_[slot].count; ++note) {
      int pitch_class = chords_[slot].notes[note] % 12;
      if (pitch_class < 0) pitch_class += 12;
      next |= uint16_t{1} << pitch_class;
    }
    mask = next;
    return true;
  }

  bool dirty() const { return dirty_; }
  void MarkSaved() { dirty_ = false; }

 private:
  Chord chords_[kCount]{};
  bool dirty_ = false;
};

static_assert(ChordStore::kSerializedBytes == 72,
              "Chord snapshot storage size changed");

extern ChordStore chord_store;

}  // namespace txi2c2midi
