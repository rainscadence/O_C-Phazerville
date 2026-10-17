#include "ChordStore.h"

#include <Arduino.h>

namespace txi2c2midi {

#if defined(ARDUINO_TEENSY41)
FLASHMEM void ChordStore::Reset() {
  for (auto& chord : chords_) chord = {};
  for (auto& scale : scales_) scale = {};
  for (auto& transpose : transpose_) transpose = 0;
  dirty_ = false;
}

DMAMEM ChordStore chord_store;
#else
ChordStore chord_store;
#endif

}  // namespace txi2c2midi
