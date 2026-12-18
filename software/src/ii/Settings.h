#pragma once
#include <cstdint>

namespace phz {
  namespace ii {
    // No hot changes to the bus. Only an explicit, intact global setting can
    // enable the follower on a detected expansion at boot.
    struct Settings {
      static constexpr uint16_t key = 0x0900;
      static constexpr uint64_t tag = 0x4949510100000000ULL;
      uint8_t address = 0x45;
      bool enabled = false;
      uint64_t Pack() const {
        const uint16_t x = address | (enabled ? 256 : 0);
        return tag | (uint64_t(uint16_t(~x)) << 16) | x;
      }
      static Settings Load(uint64_t word) {
        Settings s;
        s.address = uint8_t(word);
        s.enabled = (word & 256) != 0;
        if (s.address < 8 || s.address > 119 || word != s.Pack()) return Settings{};
        return s;
      }
    };
  }
}
