#include "QuadrantsIO.h"
#if defined(ARDUINO_TEENSY41) && !defined(NO_HEMISPHERE)
  #include "QuadrantsPreset.h"
  #include "PhzConfig.h"
namespace phz {
  namespace ii {
    // Both Quadrants slots share banks. Validate in the foreground so
    // audio mode can use the native sources without interpreting live routes.
    static Preset::Status status[32] = {};
    FLASHMEM static Preset::Status Read(int id, Preset& p) {
      return p.ReadFrom([id](unsigned key, uint64_t& v) {
        return PhzConfig::getValue((id << 11) | key, v);
      });
    }
    FLASHMEM void ScanBank() {
      Preset p;
      for (int id = 0; id < 32; ++id) {
        status[id] = Read(id, p);
  #ifndef PHZ_QUADRANTS_II
        if (status[id] == Preset::Status::Tagged) {
          Routes scratch;
          if (!p.Decode(scratch)) status[id] = Preset::Status::Invalid;
        }
  #endif
      }
    }
    void Deleted(int id) {
      status[id] = Preset::Status::Stock;
    }

    bool IsInvalid(int id) {
      return status[id] == Preset::Status::Invalid;
    }
  }
}
#endif

#ifdef PHZ_QUADRANTS_II
  #include "HSIOFrame.h"
  #include "OC_gpio.h"
  #include <Wire.h>
namespace phz {
  namespace ii {
    Settings settings;
    Follower bus;
    uint8_t address = 0;
    namespace {
      struct Lock {
  #if defined(__arm__)
        uint32_t previous;
        Lock() {
          asm volatile("mrs %0, primask\n\tcpsid i" : "=r"(previous)::"memory");
        }
        ~Lock() {
          asm volatile("dmb\n\tmsr primask, %0" ::"r"(previous) : "memory");
        }
  #else
        Lock() {}
        ~Lock() {}
  #endif
      };

      void Receive(int n) {
        uint8_t bytes[MappingWrite::kSize];
        // WireIMXRT discards unread data on STOP/restart. Never accept a prefix.
        if (n != 3 && n != 7) {
          bus.Receive(nullptr, 0);
          return;
        }
        for (int i = 0; i < n; ++i) {
          int value = Wire.read();
          if (value < 0) {
            bus.Receive(nullptr, 0);
            return;
          }
          bytes[i] = value;
        }
        bus.Receive(bytes, n);
      }
      void Request() {
        uint8_t bytes[4];
        bus.Request(bytes);
        Wire.write(bytes, sizeof(bytes));
      }
      Routes staged;
      bool custom = false;
    }
    FLASHMEM void Boot(uint64_t word) {
      settings = Settings::Load(word);
      if (I2C_Expansion && settings.enabled) {
        address = settings.address;
        Wire.onReceive(Receive);
        Wire.onRequest(Request);
        Wire.begin(address);
      } else {
        Wire.begin();
        Wire.setClock(100000);
      }
    }
    FLASHMEM void Service() {
      Follower::Packet packet;
      {
        Lock lock;
        if (!bus.Pop(packet)) return;
      }
      MappingWrite::Apply(packet.bytes, sizeof(packet.bytes), bus.routes.bank);
    }

    FLASHMEM void Resume(bool running) {
      {
        Lock lock;
        bus.open = false;
        bus.Purge();
      }
      bus.routes.bank.ClearValues();
      if (address && running) {
        for (unsigned i = 0; i < 8; ++i)
          if (bus.routes.inputs[i + 8]) HS::trigmap[i].Reset();
        Lock lock;
        bus.open = true;
      }
    }
    FLASHMEM void Invalidate() {
      if (!bus.open) return;
      Resume(true);
    }
    FLASHMEM void Replace(const Routes& routes) {
      const bool active = bus.open;
      Resume(false);
      bus.routes = routes;
      Preset p;
      custom = p.Encode(routes);
      if (active) Resume(true);
    }

    bool NeedsService(int id) {
      return custom || bus.open || status[id] != Preset::Status::Stock;
    }
    bool IsTagged(int id) {
      return status[id] != Preset::Status::Stock;
    }
    FLASHMEM bool Prepare(int id) {
      Preset p;
      switch (Read(id, p)) {
        case Preset::Status::Invalid:
          return false;
        case Preset::Status::Tagged:
          return p.Decode(staged);
        default:
          staged = Routes{};
          return true;
      }
    }
    FLASHMEM void Commit() {
      Replace(staged);
    }
    FLASHMEM void Save(int id) {
      Preset p;
      custom = p.Encode(bus.routes);
      for (unsigned i = 0; i < Preset::count; ++i) {
        const unsigned key = (id << 11) | (Preset::first + i);
        if (custom) PhzConfig::setValue(key, p.words[i]);
        else PhzConfig::deleteKey(key);
      }
      status[id] = custom ? Preset::Status::Tagged : Preset::Status::Stock;
    }
    static int Destination(const void* map, bool digital) {
      for (int i = 0; i < 8; ++i)
        if (digital ? map == &HS::trigmap[i] : map == &HS::cvmap[i]) return (digital ? 8 : 0) + i;
      return -1;
    }
    uint8_t Binding(const void* map, bool digital) {
      if (!bus.open || !custom) return 0;
      const int i = Destination(map, digital);
      return i < 0 ? 0 : bus.routes.inputs[i];
    }
    FLASHMEM const char* Label(uint8_t channel) {
      static char name[] = "I00";
      name[1] = char('0' + channel / 10);
      name[2] = char('0' + channel % 10);
      return name;
    }
    FLASHMEM bool SelectInput(const void* map, bool digital, int dir, bool atEnd) {
      if (!bus.open || !dir) return false;
      const int i = Destination(map, digital);
      if (i < 0) return false;
      auto& routes = bus.routes;
      const auto old = routes.inputs[i];
      if (!old && !atEnd) return false;
      const auto next = NextMapping(routes.bank, old, dir, Direction::Input);
      if (!old && !next) return false;
      custom = true;
      Lock lock;
      bus.Purge();
      routes.inputs[i] = next;
      if (digital) HS::trigmap[i - 8].Reset();
      return true;
    }
    FLASHMEM bool ChangeDirection(unsigned index, Direction direction, bool confirmed) {
      if (index >= 32 || unsigned(direction) > 2) return false;
      auto& r = bus.routes;
      const auto s = r.bank.Get(index);
      if (direction == s.direction) return true;
      const auto users = r.Users(index + 1);
      if ((users || s.producer) && !confirmed) return false;
      custom = true;
      if (s.producer && !SetProducer(index, 0)) return false;
      Lock lock;
      bus.Purge();
      for (unsigned i = 0; i < 16; ++i)
        if (users & (1u << i)) {
          r.inputs[i] = 0;
          if (i >= 8) HS::trigmap[i - 8].Reset();
        }
      return r.bank.SetDirection(index, direction, 0);
    }
    FLASHMEM bool SetProducer(unsigned index, unsigned producer) {
      auto& r = bus.routes;
      if (index >= 32 || producer > 8) return false;
      const auto s = r.bank.Get(index);
      if (
        s.direction != Direction::Output
        || (producer && r.outputs[producer - 1] && r.outputs[producer - 1] != index + 1)
      )
        return false;
      custom = true;
      Lock lock;
      bus.Purge();
      if (s.producer) {
        r.outputs[s.producer - 1] = 0;
        r.bank.AssignOutput(index, 0, 8);
      }
      if (!r.bank.AssignOutput(index, producer, 8)) return false;
      if (producer) r.outputs[producer - 1] = index + 1;
      return true;
    }
    FLASHMEM void ChangeRange(unsigned index, Range range) {
      custom = true;
      Lock lock;
      bus.Purge();
      bus.routes.bank.SetInputRange(index, range);
    }
  }
}
#endif
