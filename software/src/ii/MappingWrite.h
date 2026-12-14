#pragma once
#include "DirectionalMappings.h"

namespace phz {
  namespace ii {
    // Foreground decoder for one complete, owned frame. The host must reject
    // truncated transactions and recheck the active preset before applying it.
    struct MappingWrite {
      static constexpr size_t kSize = 7;

      static bool Apply(const uint8_t* bytes, size_t size, DirectionalMappings& bank) {
        if (!bytes || size != kSize || bytes[3] || bytes[4]) return false;
        const uint16_t channel = Word(bytes + 1);
        const uint16_t value = Word(bytes + 5);
        return bank.Write(bytes[0], channel, value);
      }

    private:
      static uint16_t Word(const uint8_t* p) {
        return (uint16_t(p[0]) << 8) | p[1];
      }
    };
  }
}
