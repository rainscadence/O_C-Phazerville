#pragma once
#if defined(ARDUINO_TEENSY41) && !defined(NO_HEMISPHERE)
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
    void ScanBank();
    bool Prepare(int id);
    void Save(int id);
    void Deleted(int id);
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
