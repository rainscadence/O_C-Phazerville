#include "MutationReceipts.h"

#include <Arduino.h>

#include "../ii/InterruptLock.h"
#include "../ii/compact.h"

namespace txi2c2midi {

#if defined(ARDUINO_TEENSY41)
#define PHZ_RECEIPT_FLASH FLASHMEM
#define PHZ_RECEIPT_RAM DMAMEM
#else
#define PHZ_RECEIPT_FLASH
#define PHZ_RECEIPT_RAM
#endif

PHZ_RECEIPT_FLASH void MutationReceipts::Clear() {
  phz::ii::InterruptLock lock;
  for (auto& entry : entries_) entry = {};
  next_ = 0;
}

PHZ_RECEIPT_FLASH uint8_t MutationReceipts::Begin(
    uint8_t family, uint8_t op, uint16_t tag, uint16_t key,
    bool& enqueue, bool& completion) {
  phz::ii::InterruptLock lock;
  enqueue = completion = false;
  for (auto& entry : entries_) {
    if (entry.state == Empty || entry.tag != tag) continue;
    if (entry.family != family || entry.op != op || entry.key != key)
      return PC_ARGUMENT;
    if (entry.state == Pending) return PC_BUSY;
    completion = true;
    return entry.status;
  }

  int available = -1;
  for (unsigned offset = 0; offset < kCapacity; ++offset) {
    const unsigned index = (next_ + offset) % kCapacity;
    if (entries_[index].state == Empty) {
      available = int(index);
      break;
    }
    if (available < 0 && entries_[index].state == Completed)
      available = int(index);
  }
  if (available < 0) return PC_FULL;

  auto& entry = entries_[available];
  entry.tag = tag;
  entry.key = key;
  entry.family = family;
  entry.op = op;
  entry.status = PC_BUSY;
  entry.state = Pending;
  next_ = uint8_t((available + 1) % kCapacity);
  enqueue = true;
  return PC_ADMITTED;
}

PHZ_RECEIPT_FLASH void MutationReceipts::Cancel(
    uint8_t family, uint8_t op, uint16_t tag) {
  phz::ii::InterruptLock lock;
  for (auto& entry : entries_)
    if (entry.state != Empty && entry.family == family && entry.op == op &&
        entry.tag == tag) {
      entry = {};
      return;
    }
}

PHZ_RECEIPT_FLASH void MutationReceipts::Complete(
    uint8_t family, uint8_t op, uint16_t tag, uint8_t status) {
  phz::ii::InterruptLock lock;
  for (auto& entry : entries_)
    if (entry.state == Pending && entry.family == family && entry.op == op &&
        entry.tag == tag) {
      entry.status = status;
      entry.state = Completed;
      return;
    }
}

PHZ_RECEIPT_FLASH void MutationReceipts::Forget(
    uint8_t family, uint8_t op, uint16_t tag) {
  phz::ii::InterruptLock lock;
  for (auto& entry : entries_)
    if (entry.state == Completed && entry.family == family && entry.op == op &&
        entry.tag == tag) {
      entry = {};
      return;
    }
}

PHZ_RECEIPT_RAM MutationReceipts mutation_receipts;

}  // namespace txi2c2midi
