#include "ii/QuadrantsPreset.h"
#include <cassert>
#include <cstdio>
using namespace phz::ii;
int main() {
  Routes source, dest;
  Preset p;
  assert(!p.Encode(source));
  for (unsigned i = 0; i < 8; ++i) {
    assert(source.bank.SetDirection(24 + i, Direction::Output, 0));
    assert(source.Output(i + 1, 25 + i));
    assert(source.Bind(i, i + 1) && source.Bind(8 + i, i + 1));
    assert(source.bank.SetInputRange(i, Range::Bipolar5));
    assert(source.bank.Write(2, i + 1, 0));
    assert(source.bank.Publish(i + 24, i + 1, 123));
  }
  assert(p.Encode(source));
  assert(p.Decode(dest));
  for (unsigned i = 0; i < 8; ++i) {
    assert(dest.Users(i + 1) == (257u << i) && dest.outputs[i] == 25 + i);
    assert(!dest.bank.Get(i).valid && !dest.bank.Get(i + 24).valid);
    assert(dest.bank.Get(i).range == Range::Bipolar5);
  }
  for (unsigned i = 0; i < 7; ++i) {
    auto bad = p;
    bad.words[i] ^= 1;
    assert(!bad.Decode(dest));
    Preset partial;
    assert(partial.ReadFrom([&](unsigned k, uint64_t& v) {
      if (k < 80 || k >= 87 || k == 80 + i) return false;
      v = p.words[k - 80];
      return true;
    }) == Preset::Status::Invalid);
  }
  auto check = [&](unsigned key, uint64_t value) {
    return p.ReadFrom([&](unsigned k, uint64_t& v) {
      v = value;
      return k == key;
    });
  };
  assert(check(32, 0xc0) == Preset::Status::Stock);
  assert(check(32, 0x8020) == Preset::Status::Invalid);
  assert(check(73, 1) == Preset::Status::Invalid);
  assert(check(40, 0) == Preset::Status::Invalid);
  for (unsigned k = 20; k < 22; ++k)
    for (unsigned j = 0; j < 4; ++j)
      for (uint64_t i = 0xc0; i <= 0xdf; ++i)
        assert(check(k, i << (16 * j)) == Preset::Status::Invalid);
  p.Encode(source);
  p.words[5] = 25;
  p.words[0] = p.Header();
  assert(!p.Decode(dest));
  p.Encode(source);
  p.words[4] = (p.words[4] & ~0xf0ULL) | 0x20;
  p.words[0] = p.Header();
  assert(!p.Decode(dest) && dest.outputs[0] == 25 && dest.inputs[0] == 1);
  puts("PASS Quadrants preset isolation, fanout, malformed and lab record rejection");
}
