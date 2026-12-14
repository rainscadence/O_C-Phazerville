#pragma once
#include "QuadrantsPreset.h"
#include "MappingWrite.h"
#include "OutputReply.h"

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

    // The Wire callback owns Receive/Request. The foreground masks interrupts
    // only for queue handoff and invalidation. It alone changes routing.
    struct Follower {
      Routes routes;
      static constexpr unsigned capacity = 16;
      struct Packet {
        uint8_t bytes[MappingWrite::kSize];
      };
      Packet queue[capacity];
      unsigned head = 0, size = 0;
      volatile uint32_t dropped = 0;
      OutputReply reply;
      uint32_t epoch = 0;
      bool open = false;

      void Purge() {
        ++epoch;
        head = size = 0;
        reply.Clear();
      }
      void Receive(const uint8_t* p, size_t n) {
        if (!open || !p) {
          reply.Clear();
          return;
        }
        if (n == 3) {
          reply.Select(p, n, routes.bank, epoch, open);
          return;
        }
        reply.Clear();
        if (
          n != MappingWrite::kSize || p[0] < 2 || p[0] > 4 || p[1] || !p[2] || p[2] > 32 || p[3]
          || p[4]
        )
          return;
        if (size == capacity) {
          ++dropped;
          return;
        }
        auto& packet = queue[(head + size++) % capacity];
        for (unsigned i = 0; i < n; ++i) packet.bytes[i] = p[i];
      }
      void Request(uint8_t (&out)[4]) {
        uint8_t word[2];
        reply.Take(word, epoch, open);
        out[0] = word[0];
        out[1] = word[1];
        // Crow 4.0.5 decodes unregistered raw replies as two signed words.
        // A two-byte leader just stops after the first word.
        out[2] = out[3] = 0;
      }
      bool Pop(Packet& p) {
        if (!open || !size) return false;
        p = queue[head];
        head = (head + 1) % capacity;
        --size;
        return true;
      }
    };
  }
}
