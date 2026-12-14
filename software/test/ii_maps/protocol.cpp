#include "ii/MappingWrite.h"
#include "ii/OutputReply.h"
#include "ii/DirectionalPreset.h"
#include <cassert>
#include <cstdio>
#include <climits>
#include <initializer_list>

using namespace phz::ii;
using Direction = DirectionalMappings::Direction;
using Range = VirtualInputs::Range;

static uint16_t take(OutputReply& reply, uint32_t epoch, bool open = true) {
  uint8_t bytes[2] = {255, 255};
  reply.Take(bytes, epoch, open);
  return (uint16_t(bytes[0]) << 8) | bytes[1];
}

int main() {
  static_assert(sizeof(DirectionalMappings) <= 768, "Recheck RAM before raising the bank size");
  DirectionalMappings bank;
  uint8_t frame[8] = {3, 0, 1, 0, 0, 0x10, 0, 0};
  assert(!MappingWrite::Apply(nullptr, 7, bank));
  for (size_t n = 0; n <= 8; ++n) {
    if (n != 7) assert(!MappingWrite::Apply(frame, n, bank));
  }
  for (int pos : {1, 3, 4}) {
    frame[pos] = 1;
    assert(!MappingWrite::Apply(frame, 7, bank));
    frame[pos] = 0;
  }
  for (int op = 0; op < 256; ++op) {
    frame[0] = op;
    if (op < 2 || op > 4) assert(!MappingWrite::Apply(frame, 7, bank));
  }
  assert(!bank.Get(0).valid);
  frame[0] = 3;
  for (int ch = 0; ch < 256; ++ch) {
    frame[2] = ch;
    assert(MappingWrite::Apply(frame, 7, bank) == (ch > 0 && ch <= 32));
  }
  for (size_t i = 0; i < 32; ++i) {
    frame[2] = i + 1;
    assert(bank.InputValue(i) == 3840);
    assert(bank.SetInputRange(i, Range::Bipolar5));
    assert(!bank.Get(i).valid);
    frame[0] = 3;
    frame[5] = 0xf0;
    frame[6] = 0;
    assert(MappingWrite::Apply(frame, 7, bank) && bank.InputValue(i) == -3840);
    frame[0] = 4;
    frame[5] = 0x40;
    frame[6] = 1;
    assert(!MappingWrite::Apply(frame, 7, bank) && bank.InputValue(i) == -3840);
    frame[6] = 0;
    assert(MappingWrite::Apply(frame, 7, bank) && bank.InputValue(i) == 7680);
    frame[0] = 2;
    frame[5] = frame[6] = 0;
    assert(MappingWrite::Apply(frame, 7, bank) && bank.InputValue(i) == -7680);
    assert(bank.SetDirection(i, Direction::Output, 0));
    assert(!MappingWrite::Apply(frame, 7, bank));
    assert(bank.AssignOutput(i, 1, 8));
    uint8_t query[3] = {5, 0, uint8_t(i + 1)};
    uint8_t valid[3] = {6, 0, uint8_t(i + 1)};
    OutputReply reply;
    assert(reply.Select(query, 3, bank, 1, true) && take(reply, 1) == 0);
    assert(reply.Select(valid, 3, bank, 1, true) && take(reply, 1) == 0);
    assert(bank.Publish(i, 1, 0));
    assert(reply.Select(query, 3, bank, 1, true) && take(reply, 1) == 0);
    assert(reply.Select(valid, 3, bank, 1, true) && take(reply, 1) == 1);
    assert(reply.Select(valid, 3, bank, 1, true) && take(reply, 1) == 0);
    assert(bank.Publish(i, 1, -3840));
    assert(reply.Select(query, 3, bank, 1, true) && take(reply, 1) == 0xf000);
    assert(reply.Select(valid, 3, bank, 2, true) && take(reply, 2) == 0);
    assert(reply.Select(query, 3, bank, 2, true) && take(reply, 3) == 0);
    assert(reply.Select(query, 3, bank, 3, true) && take(reply, 3, false) == 0);
    assert(reply.Select(query, 3, bank, 3, false) && take(reply, 3) == 0);
    assert(reply.Select(query, 3, bank, 3, true) && take(reply, 3) == 0xf000);
    valid[2] = uint8_t((i + 1) % 32 + 1);
    assert(reply.Select(valid, 3, bank, 3, true) && take(reply, 3) == 0);
    assert(reply.Select(query, 3, bank, 3, true));
    assert(!reply.Select(query, 2, bank, 3, true) && take(reply, 3) == 0);
    assert(!reply.Select(nullptr, 3, bank, 3, true));
    query[0] = 7;
    assert(!reply.Select(query, 3, bank, 3, true));
    uint64_t record;
    assert(PresetMappingRecord(bank, i, record));
    DirectionalMappings restored;
    assert(restored.Restore(i, record, 8));
    assert(!restored.Restore((i + 1) % 32, record, 8));
    assert(restored.Get((i + 1) % 32).direction == Direction::Input);
    assert(restored.Get(i).producer == 1 && !restored.Get(i).valid);
    assert(bank.AssignOutput(i, 0, 8));
  }
  assert(DirectionalMappings::EncodeVoltage(INT32_MAX) == 32767);
  assert(DirectionalMappings::EncodeVoltage(INT32_MIN) == 32768);
  printf(
    "PASS: all 32 mappings, frame limits, signed and normalized CV, one-shot validity, stale reads and recall. Bank size %zu bytes on host.\n",
    sizeof(bank)
  );
}
