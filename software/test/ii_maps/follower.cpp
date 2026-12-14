#include "ii/Follower.h"
#include <cassert>
#include <cstdio>
using namespace phz::ii;
int main() {
  Settings settings;
  assert(!settings.enabled && !Settings::Load(0).enabled);
  settings.enabled = true;
  for (int address = 0; address < 256; ++address) {
    settings.address = address;
    const auto word = settings.Pack();
    assert(Settings::Load(word).enabled == (address >= 8 && address <= 119));
    for (unsigned i = 0; i < 64; ++i) assert(!Settings::Load(word ^ (uint64_t(1) << i)).enabled);
  }
  Follower f;
  Follower::Packet packet;
  uint8_t p[] = {3, 0, 1, 0, 0, 0, 0};
  f.Receive(p, 7);
  assert(!f.Pop(packet));
  f.open = true;
  for (unsigned n = 0; n < 300; ++n)
    if (n != 7) f.Receive(p, n);
  assert(!f.size);
  for (unsigned pass = 0; pass < 3; ++pass) {
    for (unsigned i = 0; i < 20; ++i) {
      p[6] = uint8_t(i);
      f.Receive(p, 7);
    }
    assert(f.size == 16 && f.dropped == 4 * (pass + 1));
    for (unsigned i = 0; i < 16; ++i) {
      assert(f.Pop(packet) && packet.bytes[6] == i);
      assert(MappingWrite::Apply(packet.bytes, 7, f.routes.bank));
    }
    assert(!f.Pop(packet));
  }
  uint8_t query[] = {5, 0, 32}, valid[] = {6, 0, 32}, out[4];
  assert(f.routes.bank.SetDirection(31, Direction::Output, 0));
  assert(f.routes.Output(8, 32));
  for (int v = -15360; v <= 15360; v += 128) {
    assert(f.routes.bank.Publish(31, 8, v));
    f.Receive(query, 3);
    f.Request(out);
    assert(((out[0] << 8) | out[1]) == DirectionalMappings::EncodeVoltage(v));
    assert(!out[2] && !out[3]);
    f.Receive(valid, 3);
    f.Request(out);
    assert(out[1] == 1);
    f.Receive(valid, 3);
    f.Request(out);
    assert(!out[1]);
  }
  f.Receive(p, 7);
  f.Receive(query, 3);
  f.Purge();
  f.Request(out);
  assert(!out[0] && !out[1] && !f.Pop(packet));
  f.Receive(valid, 3);
  f.Request(out);
  assert(!out[1]);
  puts(
    "PASS disabled boot, every address and bit flip, bounded FIFO, overflow, restart, signed Crow replies"
  );
}
