// Slot A reads native mappings and checks the bank without a live follower.
#define MULTIBOOT 0
#define USB_MIDI_AUDIO_SERIAL
#include "ii/QuadrantsIO.cpp"
#include <cassert>
#include <cstdio>

#ifdef PHZ_QUADRANTS_II
  #error "USB audio must never enable the Quadrants follower"
#endif

int main() {
  using namespace phz::ii;
  Routes source;
  assert(source.Bind(0, 1) && source.Bind(15, 2));
  assert(source.bank.SetDirection(31, Direction::Output, 0));
  assert(source.Output(8, 32));
  Preset p;
  assert(p.Encode(source));
  for (unsigned id = 0; id < 32; ++id) {
    for (unsigned k = 0; k < Preset::count; ++k)
      PhzConfig::setValue((id << 11) | (Preset::first + k), p.words[k]);
  }
  const auto saved = PhzConfig::storage;
  ScanBank();
  for (int id = 0; id < 32; ++id) assert(!IsInvalid(id));
  assert(PhzConfig::storage == saved);

  // Reject a partial tag, an incompatible lab bank and a valid checksum
  // containing an impossible destination. Keep unrelated presets intact.
  PhzConfig::deleteKey(Preset::first);
  PhzConfig::setValue((1 << 11) | 40, 0);
  p.words[5] |= 255;
  PhzConfig::setValue((31 << 11) | (Preset::first + 5), p.words[5]);
  PhzConfig::setValue((31 << 11) | Preset::first, p.Header());
  ScanBank();
  assert(IsInvalid(0) && IsInvalid(1) && IsInvalid(31) && !IsInvalid(2));
  PhzConfig::storage.clear();
  ScanBank();
  for (int id = 0; id < 32; ++id) assert(!IsInvalid(id));
  puts("PASS audio slot has no follower and preserves all 32 tagged records during validation");
}
