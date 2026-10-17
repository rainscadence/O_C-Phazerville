#include <assert.h>
#include <string.h>

#include "ii/compact.h"
#include "txi2c2midi/ChordStore.h"
#include "txi2c2midi/MidiSettings.h"

using txi2c2midi::ChordStore;

static ChordStore::Chord Read(const ChordStore& store, unsigned slot) {
  ChordStore::Chord chord;
  assert(store.Read(slot,chord));
  return chord;
}

int main() {
  ChordStore store;
  ChordStore::Chord chord;
  uint16_t mask = 0xbeef;
  assert(!store.dirty());
  assert(!store.Read(8,chord));
  assert(!store.PitchClassMask(0,mask) && mask == 0xbeef);

  // Upstream I2M.C.B R100010011 -> notes inserted at the front.
  assert(store.DefineBitmap(1,0x0191));
  chord = Read(store,0);
  assert(chord.count == 4);
  const int8_t expected[] = {8,7,4,0};
  assert(!memcmp(chord.notes,expected,sizeof expected));
  assert(store.PitchClassMask(0,mask) && mask == 0x0191);
  assert(store.dirty());
  store.MarkSaved();
  assert(!store.dirty());

  // More than eight notes retains the highest eight, descending, exactly as
  // the pinned upstream insert-at-zero loop does.
  assert(store.DefineBitmap(8,0xffff));
  chord = Read(store,7);
  assert(chord.count == 8);
  for (unsigned note = 0; note < 8; ++note)
    assert(chord.notes[note] == 15 - int(note));
  assert(store.PitchClassMask(7,mask) && mask == 0x0f0f);

  // Selector zero applies one definition to all eight chords; zero clears.
  assert(store.DefineBitmap(0,uint16_t((1u << 12) | 1u)));
  for (unsigned slot = 0; slot < ChordStore::kCount; ++slot) {
    chord = Read(store,slot);
    assert(chord.count == 2 && chord.notes[0] == 12 && chord.notes[1] == 0);
    assert(store.PitchClassMask(slot,mask) && mask == 1);
  }
  assert(store.DefineBitmap(4,0));
  assert(Read(store,3).count == 0);
  assert(!store.PitchClassMask(3,mask));
  const auto before = Read(store,0);
  assert(!store.DefineBitmap(9,1));
  const auto after = Read(store,0);
  assert(!memcmp(&before,&after,sizeof before));

  // I2C2MIDI-compatible scale-degree transpose preserves an outside tone's
  // chromatic delta from the lower/bracketing scale degree.
  ChordStore transformed;
  assert(transformed.DefineBitmap(1,0x0191)); // 0,4,7,8
  assert(transformed.DefineBitmap(2,0x0ab5)); // C major
  assert(transformed.SnapshotScale(1,2));
  int16_t rendered[ChordStore::kMaxNotes]{};
  unsigned rendered_count = 0;
  assert(transformed.Render(0,rendered,rendered_count));
  const int16_t original[] = {0,4,7,8};
  assert(rendered_count == 4 && !memcmp(rendered,original,sizeof original));
  assert(transformed.SetTranspose(1,1));
  assert(transformed.Render(0,rendered,rendered_count));
  const int16_t degree_one[] = {2,5,9,10};
  assert(rendered_count == 4 &&
         !memcmp(rendered,degree_one,sizeof degree_one));
  assert(transformed.SetTranspose(1,3));
  assert(transformed.Render(0,rendered,rendered_count));
  const int16_t degree_three[] = {5,9,12,13};
  assert(rendered_count == 4 &&
         !memcmp(rendered,degree_three,sizeof degree_three));

  // C.SC snapshots the source. Later source edits do not alter the target
  // until C.SC is explicitly reissued.
  assert(transformed.DefineBitmap(2,0x05ad)); // C natural minor
  assert(transformed.SetTranspose(1,1));
  assert(transformed.Render(0,rendered,rendered_count));
  assert(!memcmp(rendered,degree_one,sizeof degree_one));
  assert(transformed.SnapshotScale(1,2));
  assert(transformed.Render(0,rendered,rendered_count));
  const int16_t minor_degree_one[] = {2,6,8,10};
  assert(!memcmp(rendered,minor_degree_one,sizeof minor_degree_one));

  // Source 0 removes the scale link and returns transpose to chromatic steps.
  assert(transformed.SnapshotScale(1,0));
  assert(transformed.Render(0,rendered,rendered_count));
  const int16_t chromatic_one[] = {1,5,8,9};
  assert(!memcmp(rendered,chromatic_one,sizeof chromatic_one));
  assert(!transformed.SnapshotScale(1,3)); // empty source is unavailable

  // Transform state has an explicit persistence representation.
  assert(transformed.SnapshotScale(1,2));
  assert(transformed.SetTranspose(1,-2));
  ChordStore::Scale scale;
  assert(transformed.ReadScale(0,scale));
  ChordStore restored_transform;
  assert(restored_transform.Restore(0,Read(transformed,0)));
  assert(restored_transform.RestoreScale(0,scale,-2));
  assert(restored_transform.Render(0,rendered,rendered_count));
  const int16_t minor_down_two[] = {-4,1,3,5};
  assert(!memcmp(rendered,minor_down_two,sizeof minor_down_two));
  assert(restored_transform.Transpose(0) == -2);

  // Playback consumes the transformed notes first, then applies the distinct
  // final-pitch stage to each emitted MIDI note.
  struct Lock { Lock() {} };
  struct Sink {
    uint8_t notes[8]{};
    unsigned count = 0;
    void On(uint8_t channel, uint8_t note, uint8_t velocity) {
      assert(channel == 0 && velocity == 100 && count < 8);
      notes[count++] = note;
    }
    void Off(uint8_t, uint8_t) {}
  } sink;
  struct PassPitch {
    bool Apply(uint8_t, uint8_t note, uint8_t& output) {
      output = note;
      return true;
    }
  } pass_pitch;
  txi2c2midi::MidiControl<Lock> midi;
  ChordStore playback;
  assert(playback.DefineBitmap(1,0x0191));
  assert(playback.DefineBitmap(2,0x0ab5));
  assert(playback.SnapshotScale(1,2));
  assert(playback.SetTranspose(1,1));
  assert(playback.Render(0,rendered,rendered_count));
  midi.PlayChord(sink,pass_pitch,0,60,100,rendered,rendered_count,10);
  const uint8_t sounding[] = {62,65,69,70};
  assert(sink.count == 4 && !memcmp(sink.notes,sounding,sizeof sounding));
  struct LockedPitch {
    bool Apply(uint8_t, uint8_t note, uint8_t& output) {
      output = uint8_t(note + 1);
      return true;
    }
  } locked_pitch;
  Sink locked_sink;
  midi.PlayChord(
      locked_sink,locked_pitch,0,60,100,rendered,rendered_count,20);
  const uint8_t locked[] = {63,66,70,71};
  assert(locked_sink.count == 4 &&
         !memcmp(locked_sink.notes,locked,sizeof locked));

  // Persistence accepts ordered notes across octaves without collapsing them.
  ChordStore restored;
  ChordStore::Chord voiced;
  voiced.count = 4;
  voiced.notes[0] = -12;
  voiced.notes[1] = 0;
  voiced.notes[2] = 7;
  voiced.notes[3] = 12;
  assert(restored.Restore(2,voiced));
  assert(restored.PitchClassMask(2,mask) && mask == 0x0081);
  voiced.count = 9;
  assert(!restored.Restore(2,voiced));
  voiced.count = 1;
  voiced.notes[0] = INT8_MIN;
  assert(!restored.Restore(2,voiced));

  pc_midi_request request{};
  request.op = PC_MIDI_CHORD_BITMAP;
  request.tag = 0x1234;
  request.chord = 0;
  request.bitmap = 0x8421;
  uint8_t bytes[9]{};
  size_t written = 0;
  assert(pc_midi_encode(&request,bytes,sizeof bytes,&written));
  const uint8_t golden[] = {0x50,1,PC_FAMILY_MIDI,PC_MIDI_CHORD_BITMAP,
                            0x12,0x34,0,0x84,0x21};
  assert(written == sizeof golden && !memcmp(bytes,golden,sizeof golden));
  pc_midi_request decoded{};
  assert(pc_midi_decode(bytes,written,&decoded));
  assert(decoded.op == request.op && decoded.tag == request.tag &&
         decoded.chord == request.chord && decoded.bitmap == request.bitmap);
  assert(store.ApplyWire(decoded));

  uint8_t reply[] = {0x52,1,PC_FAMILY_MIDI,PC_MIDI_CHORD_BITMAP,
                     0x12,0x34,PC_ADMITTED,0,0};
  uint8_t status = 0xff;
  assert(pc_midi_match(&request,reply,sizeof reply,&status) &&
         status == PC_ADMITTED);
  reply[6] = PC_FULL;
  assert(pc_midi_match(&request,reply,sizeof reply,&status) &&
         status == PC_FULL);
  reply[7] = 1;
  assert(!pc_midi_match(&request,reply,sizeof reply,&status));

  request.op = PC_MIDI_CHORD_SCALE;
  request.chord = 1;
  request.bitmap = 2;
  assert(pc_midi_encode(&request,bytes,sizeof bytes,&written));
  assert(pc_midi_decode(bytes,written,&decoded));
  assert(decoded.op == request.op && decoded.chord == 1 &&
         decoded.bitmap == 2);
  request.bitmap = 9;
  assert(!pc_midi_encode(&request,bytes,sizeof bytes,&written));

  request.op = PC_MIDI_CHORD_TRANSPOSE;
  request.bitmap = uint16_t(int16_t(-127));
  assert(pc_midi_encode(&request,bytes,sizeof bytes,&written));
  assert(pc_midi_decode(bytes,written,&decoded));
  assert(int16_t(decoded.bitmap) == -127);
  request.bitmap = uint16_t(int16_t(-128));
  assert(!pc_midi_encode(&request,bytes,sizeof bytes,&written));

  request.op = PC_MIDI_CHORD_PLAY;
  request.chord = uint8_t((15 << 4) | 8);
  request.bitmap = uint16_t((127 << 8) | 127);
  assert(pc_midi_encode(&request,bytes,sizeof bytes,&written));
  assert(pc_midi_decode(bytes,written,&decoded));
  assert(decoded.chord == request.chord && decoded.bitmap == request.bitmap);
  request.chord = uint8_t(1 << 4); // no chord in low nibble
  assert(!pc_midi_encode(&request,bytes,sizeof bytes,&written));

  decoded = {};
  for (size_t size = 0; size <= sizeof bytes; ++size)
    if (size != sizeof bytes) assert(!pc_midi_decode(bytes,size,&decoded));
  request.chord = 9;
  assert(!pc_midi_encode(&request,bytes,sizeof bytes,&written));
  request.chord = 1;
  request.tag = 0;
  assert(!pc_midi_encode(&request,bytes,sizeof bytes,&written));
  return 0;
}
