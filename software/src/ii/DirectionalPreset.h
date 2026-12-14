#pragma once
#include "DirectionalMappings.h"

namespace phz {
  namespace ii {
    constexpr uint16_t kIiUsageKey = 72; // after map records 40..71
    inline uint64_t IiUsageRecord(uint32_t mask) {
      return (UINT64_C(0x4955) << 48) | (UINT64_C(1) << 32) | mask;
    }
    // The host supplies the usage mask and validates the preset container separately.
    template <class Read>
    bool ValidateIiUsage(Read read, const DirectionalMappings& bank) {
      uint32_t outputs = 0;
      for (size_t i = 0; i < DirectionalMappings::kCount; ++i)
        if (bank.Get(i).direction == DirectionalMappings::Direction::Output)
          outputs |= uint32_t(1) << i;
      if (!outputs) return true; // legacy input-only presets need no new record
      uint64_t record = 0;
      return read(kIiUsageKey, record) && (record >> 32) == UINT64_C(0x49550001)
        && !(uint32_t(record) & outputs);
    }
    inline bool PresetMappingRecord(const DirectionalMappings& bank, size_t index, uint64_t& out) {
      if (index >= DirectionalMappings::kCount) return false;
      const auto snap = bank.Get(index);
      switch (snap.direction) {
        case DirectionalMappings::Direction::Off:
          out = 0;
          return true;
        case DirectionalMappings::Direction::Input:
          out = static_cast<uint64_t>(snap.range);
          return true;
        case DirectionalMappings::Direction::Output:
          return bank.Record(index, out);
      }
      return false;
    }
  }
}
