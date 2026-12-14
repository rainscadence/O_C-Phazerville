#pragma once
#include <map>
namespace PhzConfig {
  std::map<uint16_t, uint64_t> storage;
  bool getValue(uint16_t key, uint64_t& word) {
    const auto it = storage.find(key);
    if (it == storage.end()) return false;
    word = it->second;
    return true;
  }
  void setValue(uint16_t key, uint64_t word) {
    storage[key] = word;
  }
  void deleteKey(uint16_t key) {
    storage.erase(key);
  }
}
