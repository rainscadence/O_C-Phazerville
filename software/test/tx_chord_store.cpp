#include <assert.h>
#include <string.h>

#include "ii/compact.h"
#include "txi2c2midi/ChordStore.h"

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
