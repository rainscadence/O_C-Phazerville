#pragma once
#include "OC_options.h"

// MULTIBOOT is the linked slot. The saved boot choice can differ from
// the running image after a temporary selection in the boot menu.
#if defined(ARDUINO_TEENSY41) && !defined(NO_HEMISPHERE) && defined(MULTIBOOT) && MULTIBOOT == 1 \
  && defined(USB_MIDI) && !defined(USB_MIDI_AUDIO_SERIAL)
  #define PHZ_QUADRANTS_II
#endif

#if defined(ARDUINO_TEENSY41) && !defined(NO_HEMISPHERE)
namespace phz {
  namespace ii {
    void ScanBank();
    void Deleted(int id);
    bool IsInvalid(int id);
  }
}
#endif

#ifdef PHZ_QUADRANTS_II
  #include "Follower.h"
namespace phz {
  namespace ii {
    extern Settings settings;
    extern Follower bus;
    extern uint8_t address;
    void Boot(uint64_t word);
    void Resume(bool running);
    void Service();
    void Replace(const Routes& routes);
    void Invalidate();
    bool Prepare(int id);
    void Save(int id);
    bool NeedsService(int id);
    bool IsTagged(int id);
    void Commit();
    uint8_t Binding(const void* map, bool digital);
    const char* Label(uint8_t channel);
    bool SelectInput(const void* map, bool digital, int dir, bool atEnd);
    bool ChangeDirection(unsigned index, Direction direction, bool confirmed);
    bool SetProducer(unsigned index, unsigned producer);
    void ChangeRange(unsigned index, Range range);
  }
}
#endif
