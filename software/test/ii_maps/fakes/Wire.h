#pragma once
#include <cassert>
#include <cstring>
struct FakeWire {
  void (*receive)(int) = nullptr;
  void (*request)() = nullptr;
  int address = 0;
  uint8_t in[10] = {}, out[4] = {};
  unsigned pos = 0;
  void onReceive(void (*fn)(int)) {
    receive = fn;
  }
  void onRequest(void (*fn)()) {
    request = fn;
  }
  void begin(int a = 0) {
    address = a;
  }
  void setClock(int hz) {
    assert(hz == 100000);
  }
  int read() {
    return in[pos++];
  }
  void write(const uint8_t* bytes, size_t n) {
    assert(n == 4);
    memcpy(out, bytes, n);
  }
  void send(const uint8_t* bytes, size_t n) {
    assert(n <= sizeof(in));
    memcpy(in, bytes, n);
    pos = 0;
    receive(int(n));
  }
} Wire;
