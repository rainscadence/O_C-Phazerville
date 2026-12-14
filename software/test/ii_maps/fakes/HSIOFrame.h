#pragma once
namespace HS {
  struct Input {
    int resets = 0;
    void Reset() {
      ++resets;
    }
  };
  Input cvmap[8], trigmap[8];
}
