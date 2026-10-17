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
  static constexpr unsigned kSerializedScaleBytes = 1 + kMaxNotes + 1;
  static constexpr unsigned kSerializedBytes =
      kCount * (kSerializedChordBytes + kSerializedScaleBytes);

  struct Chord {
    int8_t notes[kMaxNotes]{};
    uint8_t count = 0;
  };

  struct Scale {
    int8_t notes[kMaxNotes]{};
    uint8_t count = 0;
  };

#if defined(ARDUINO_TEENSY41)
  void Reset();
#else
  void Reset() {
    for (auto& chord : chords_) chord = {};
    for (auto& scale : scales_) scale = {};
    for (auto& transpose : transpose_) transpose = 0;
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
    switch (request.op) {
      case PC_MIDI_CHORD_BITMAP:
        return DefineBitmap(request.chord,request.bitmap);
      case PC_MIDI_CHORD_SCALE:
        return SnapshotScale(request.chord,request.bitmap);
      case PC_MIDI_CHORD_TRANSPOSE:
        return SetTranspose(request.chord,int16_t(request.bitmap));
      default:
        return false;
    }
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

  // Snapshot the current rendered source chord as the target's scale. Source
  // zero removes the scale and restores chromatic semitone transposition.
  // Selectors are one-based; target zero applies to all eight chords.
  bool SnapshotScale(unsigned selector, unsigned source) {
    if (selector > kCount || source > kCount) return false;
    Scale next;
    if (source) {
      int16_t rendered[kMaxNotes]{};
      unsigned count = 0;
      if (!Render(source - 1,rendered,count) || !count) return false;
      next.count = uint8_t(count);
      for (unsigned note = 0; note < count; ++note) {
        if (rendered[note] < INT8_MIN + 1 || rendered[note] > INT8_MAX)
          return false;
        next.notes[note] = int8_t(rendered[note]);
      }
    }
    const unsigned first = selector ? selector - 1 : 0;
    const unsigned end = selector ? selector : kCount;
    for (unsigned chord = first; chord < end; ++chord)
      scales_[chord] = next;
    dirty_ = true;
    return true;
  }

  bool SetTranspose(unsigned selector, int value) {
    if (selector > kCount || value < -127 || value > 127) return false;
    const unsigned first = selector ? selector - 1 : 0;
    const unsigned end = selector ? selector : kCount;
    for (unsigned chord = first; chord < end; ++chord)
      transpose_[chord] = int8_t(value);
    dirty_ = true;
    return true;
  }

  // Render in musical order. A scale converts each source pitch to a scale
  // degree plus the chromatic delta from its lower/bracketing degree; degree
  // transpose moves the degree while preserving that delta.
  bool Render(unsigned slot, int16_t (&out)[kMaxNotes],
              unsigned& count) const {
    count = 0;
    if (slot >= kCount || !chords_[slot].count) return false;
    const Chord& chord = chords_[slot];
    const Scale& scale = scales_[slot];
    for (unsigned index = 0; index < chord.count; ++index) {
      const int note = chord.notes[chord.count - 1 - index];
      int result = note + transpose_[slot];
      if (scale.count) {
        int pitch_class = note % 12;
        if (pitch_class < 0) pitch_class += 12;
        unsigned degree = 0;
        for (unsigned candidate = 0; candidate < scale.count; ++candidate) {
          if (pitch_class == scale.notes[candidate]) {
            degree = candidate;
            break;
          }
          if (candidate + 1 < scale.count &&
              pitch_class > scale.notes[candidate] &&
              pitch_class < scale.notes[candidate + 1]) {
            degree = candidate;
            break;
          }
        }
        const int delta = note - scale.notes[degree];
        const int shifted = int(degree) + transpose_[slot];
        int octave = shifted / int(scale.count);
        int wrapped = shifted % int(scale.count);
        if (wrapped < 0) {
          wrapped += scale.count;
          --octave;
        }
        result = scale.notes[wrapped] + octave * 12 + delta;
      }
      out[index] = int16_t(result);
    }
    count = chord.count;
    return true;
  }

  bool ReadScale(unsigned slot, Scale& out) const {
    if (slot >= kCount) return false;
    out = scales_[slot];
    return true;
  }

  int Transpose(unsigned slot) const {
    return slot < kCount ? transpose_[slot] : 0;
  }

  bool RestoreScale(unsigned slot, const Scale& scale, int transpose) {
    if (slot >= kCount || scale.count > kMaxNotes || transpose < -127 ||
        transpose > 127)
      return false;
    for (unsigned note = 0; note < scale.count; ++note)
      if (scale.notes[note] == INT8_MIN) return false;
    scales_[slot] = scale;
    transpose_[slot] = int8_t(transpose);
    return true;
  }

  bool dirty() const { return dirty_; }
  void MarkSaved() { dirty_ = false; }

 private:
  Chord chords_[kCount]{};
  Scale scales_[kCount]{};
  int8_t transpose_[kCount]{};
  bool dirty_ = false;
};

static_assert(ChordStore::kSerializedBytes == 152,
              "Chord snapshot storage size changed");

extern ChordStore chord_store;

}  // namespace txi2c2midi
