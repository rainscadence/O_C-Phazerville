#pragma once
#include "MappingSelection.h"

namespace phz {
  namespace ii {
    using Direction = DirectionalMappings::Direction;
    using Range = VirtualInputs::Range;

    // Destination numbers are independent of the stock source enums. CV1..8,
    // then TR1..8. The native source remains the fallback when ii is disabled.
    struct Routes {
      DirectionalMappings bank;
      uint8_t inputs[16] = {};
      uint8_t outputs[8] = {}; // inverse cache, A..H, never serialized

      bool Bind(unsigned dest, unsigned channel) {
        if (dest >= 16 || channel > 32 || !CanSelectMapping(bank, channel, Direction::Input))
          return false;
        inputs[dest] = channel;
        return true;
      }
      uint16_t Users(unsigned channel) const {
        uint16_t mask = 0;
        for (unsigned i = 0; i < 16; ++i)
          if (inputs[i] == channel) mask |= 1u << i;
        return mask;
      }
      bool Output(unsigned producer, unsigned channel) {
        if (channel > 32 || producer > 8 || !bank.RouteOutput(producer, channel, 8)) return false;
        outputs[producer - 1] = channel;
        return true;
      }
    };

    struct Preset {
      // Lower 11 bits in the Quadrants bank. Keys 40..73 belong to the
      // incompatible experimental layout. DeletePreset covers 0..99.
      static constexpr unsigned first = 80, count = 7;
      uint64_t words[count] = {};

      uint64_t Header() const {
        uint32_t hash = 2166136261u;
        for (unsigned i = 1; i < count; ++i)
          for (unsigned shift = 0; shift < 64; shift += 8)
            hash = (hash ^ uint8_t(words[i] >> shift)) * 16777619u;
        return 0x4949510100000000ULL | hash; // IIQ version 1
      }

      // Returns false for a completely stock preset. Remove any previous extra keys.
      bool Encode(const Routes& routes) {
        *this = Preset{};
        bool custom = false;
        for (unsigned i = 0; i < 32; ++i) {
          const auto s = routes.bank.Get(i);
          const unsigned b = unsigned(s.range) | (unsigned(s.direction) << 2) | (s.producer << 4);
          words[1 + i / 8] |= uint64_t(b) << (8 * (i % 8));
          custom |= b != 5;
        }
        for (unsigned i = 0; i < 16; ++i) {
          words[5 + i / 8] |= uint64_t(routes.inputs[i]) << (8 * (i % 8));
          custom |= routes.inputs[i] != 0;
        }
        words[0] = Header();
        return custom;
      }

      bool Decode(Routes& dest) const {
        if (words[0] != Header()) return false;
        Routes next;
        for (unsigned i = 0; i < 32; ++i) {
          const uint8_t b = words[1 + i / 8] >> (8 * (i % 8));
          const auto dir = Direction((b >> 2) & 3);
          const auto range = Range(b & 3);
          const unsigned producer = b >> 4;
          if (
            range == Range::Off || !next.bank.SetInputRange(i, range)
            || !next.bank.SetDirection(i, dir, 0) || (producer && !next.Output(producer, i + 1))
          )
            return false;
        }
        for (unsigned i = 0; i < 16; ++i)
          if (!next.Bind(i, uint8_t(words[5 + i / 8] >> (8 * (i % 8))))) return false;
        // RouteOutput permits moving a producer in the editor. A serialized
        // duplicate is invalid, even if the final owner would otherwise be valid.
        for (unsigned i = 0; i < 32; ++i)
          if (next.bank.Get(i).producer != ((words[1 + i / 8] >> (8 * (i % 8) + 4)) & 15))
            return false;
        dest = next;
        return true;
      }

      enum class Status { Stock, Tagged, Invalid };
      template <class Read>
      Status ReadFrom(Read get) {
        uint64_t v;
        for (unsigned key = 40; key <= 73; ++key)
          if (get(key, v)) return Status::Invalid;
        for (unsigned key = 20; key < 22; ++key)
          if (get(key, v))
            for (unsigned shift = 0; shift < 64; shift += 16)
              if (((v >> shift) & 0xe0) == 0xc0) return Status::Invalid;
        // Keep 0xc0 HID triggers. Lab typed triggers used deprecated type 1
        // plus an encoded divider outside the legacy range.
        for (unsigned key = 32; key < 36; ++key)
          if (get(key, v))
            for (unsigned shift = 0; shift < 64; shift += 32) {
              const uint16_t x = v >> shift;
              if ((x & 0xe0) == 0x20 && (x >> 8) >= 0x80 && (x >> 8) <= 0xd8)
                return Status::Invalid;
            }
        unsigned found = 0;
        for (unsigned i = 0; i < count; ++i) found += get(first + i, words[i]);
        if (!found) return Status::Stock;
        if (found != count || words[0] != Header()) return Status::Invalid;
        return Status::Tagged;
      }
    };
  }
}
