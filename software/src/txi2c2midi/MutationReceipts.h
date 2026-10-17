#pragma once

#include <stdint.h>

namespace txi2c2midi {

// Bounded correlated completion storage for deferred compact mutations. The
// first identical request is admitted to the ordered ingress FIFO; a repeated
// request with the same tag is a status query and is never enqueued twice.
class MutationReceipts {
 public:
  static constexpr unsigned kCapacity = 8;

  void Clear();
  uint8_t Begin(uint8_t family, uint8_t op, uint16_t tag, uint16_t key,
                bool& enqueue, bool& completion);
  void Cancel(uint8_t family, uint8_t op, uint16_t tag);
  void Complete(uint8_t family, uint8_t op, uint16_t tag, uint8_t status);
  void Forget(uint8_t family, uint8_t op, uint16_t tag);

 private:
  enum : uint8_t { Empty, Pending, Completed };
  struct Entry {
    uint16_t tag = 0;
    uint16_t key = 0;
    uint8_t family = 0;
    uint8_t op = 0;
    uint8_t status = 0;
    uint8_t state = Empty;
  };
  Entry entries_[kCapacity]{};
  uint8_t next_ = 0;
};

static_assert(sizeof(MutationReceipts) <= 68,
              "Completion receipts exceeded their RAM2 budget");

extern MutationReceipts mutation_receipts;

}  // namespace txi2c2midi
