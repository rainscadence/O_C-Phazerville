// Exercise the firmware's actual serializer on disposable media.
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include "ii/Follower.h"

using Bytes = std::vector<uint8_t>;
static int budget = -1, bad_seek = -1;
static bool corrupt_key = false;
struct File {
  Bytes* bytes = nullptr;
  size_t pos = 0;
  bool writing = false;
  operator bool() const {
    return bytes != nullptr;
  }
  size_t size() const {
    return bytes->size();
  }
  bool seek(size_t n) {
    if (bad_seek >= 0 && bad_seek-- == 0) return false;
    pos = n;
    return n <= size();
  }
  bool available() const {
    return pos < size();
  }
  int read() {
    return available() ? (*bytes)[pos++] : -1;
  }
  size_t read(void* out, size_t n) {
    n = std::min(n, size() - pos);
    if (n) memcpy(out, bytes->data() + pos, n);
    pos += n;
    return n;
  }
  size_t write(const void* src, size_t n) {
    if (budget >= 0) {
      n = std::min(n, size_t(budget));
      budget -= n;
    }
    if (pos + n > size()) bytes->resize(pos + n);
    if (n) memcpy(bytes->data() + pos, src, n);
    pos += n;
    return n;
  }
  void close() {
    if (writing && corrupt_key && size() > 12) (*bytes)[12] ^= 1;
    bytes = nullptr;
  }
};
struct FS {
  std::map<std::string, Bytes> files;
  bool block_open = false, block_verify = false, block_move = false;
  bool block_promote = false, block_restore = false, block_cleanup = false;
  bool exists(const char* name) {
    return files.count(name);
  }
  File open(const char* name, int write = 0) {
    if (write ? block_open : (!exists(name) || (block_verify && strstr(name, ".TMP")))) return {};
    return {&files[name], 0, bool(write)};
  }
  bool remove(const char* name) {
    if (block_cleanup && strstr(name, ".OLD")) return false;
    return files.erase(name);
  }
  bool rename(const char* a, const char* b) {
    if (
      (block_promote && strstr(a, ".TMP")) || (block_restore && strstr(a, ".OLD"))
      || (block_move && strstr(b, ".OLD")) || !exists(a) || exists(b)
    )
      return false;
    files[b] = files[a];
    return files.erase(a);
  }
};
using LittleFS_Program = FS;
#define FILE_READ 0
#define FILE_WRITE_BEGIN 2
#define FLASHMEM
#define SERIAL_PRINTLN(...)
namespace HS {
  enum { ERROR_POPUP };
  unsigned errors = 0;
  void PokePopup(int, const char*) {
    ++errors;
  }
}
#include "PhzConfig.h"
namespace PhzConfig {
  LittleFS_Program myfs;
  File dataFile;
  ConfigMap cfg_store, data_store;
  constexpr size_t HEADER_SIZE = 12;
#include "storage.inc"
}
using namespace PhzConfig;
using phz::ii::Settings;

static void faults(const char* path, bool bank) {
  FS fs;
  clear_config();
  setValue(256, 1 << 17);
  if (bank) setData(300, 26);
  assert(save_config(path, fs));
  const auto before = fs.files;
  const auto old = std::string(path) + ".OLD";
  setValue(259, 999);
  auto failed = [&]() {
    const auto errors = HS::errors;
    assert(!save_config(path, fs) && fs.files == before && HS::errors > errors);
  };
  const int bytes = 2 * (12 + 10) + 10 * (cfg_store.size() + data_store.size());
  for (int n = 0; n < bytes; ++n) {
    budget = n;
    failed();
  }
  budget = -1;
  for (int n = 0; n < 4; ++n) {
    bad_seek = n;
    failed();
  }
  bad_seek = -1;
  for (bool* flag :
       {&corrupt_key, &fs.block_open, &fs.block_verify, &fs.block_move, &fs.block_promote}) {
    *flag = true;
    failed();
    *flag = false;
  }
  for (const auto& collision : {old, std::string(stage)}) {
    fs.files[collision] = {1, 2, 3};
    const auto saved = fs.files;
    assert(!save_config(path, fs) && fs.files == saved);
    fs.files = before;
  }
  fs.block_promote = fs.block_restore = true;
  assert(!save_config(path, fs) && !fs.exists(path) && fs.files.at(old) == before.at(path));
  fs.block_promote = fs.block_restore = false;
  assert(
    pending_recovery(path, fs) && !save_config(path, fs) && fs.files.at(old) == before.at(path)
  );
  fs.files.clear();
  fs.block_promote = true;
  assert(!save_config(path, fs) && fs.files.empty());
  fs.block_promote = false;
  fs.files = before;
  fs.block_cleanup = true;
  assert(save_config(path, fs) && fs.files.at(old) == before.at(path));
  assert(load_config(path, fs) && cfg_store.at(259) == 999 && !save_config(path, fs));
  printf(
    "PASS %s: %d short writes, 4 seeks, readback, collisions, rename and recovery faults\n",
    path,
    bytes
  );
}

int main() {
  faults("BANK_000.DAT", true);
  faults(CONFIG_FILENAME, false);
  clear_config();
  setValue(256, 1 << 17);
  for (int i = 0; i < 40; ++i) setValue(i, i);
  assert(save_config() && backup_config());
  assert(myfs.files.at(CONFIG_FILENAME) == myfs.files.at(BACKUP_FILENAME));
  Settings on;
  on.enabled = true;
  for (bool prior : {false, true}) {
    if (prior) setValue(Settings::key, on.Pack());
    else deleteKey(Settings::key);
    assert(save_config());
    for (bool rename : {false, true}) {
      auto before = myfs.files;
      if (prior) deleteKey(Settings::key);
      else setValue(Settings::key, on.Pack());
      myfs.block_promote = rename;
      budget = rename ? -1 : 13;
      assert(!save_config() && !backup_config() && before == myfs.files);
      budget = -1;
      myfs.block_promote = false;
      clear_config();
      assert(load_config());
      uint64_t word = 0;
      getValue(Settings::key, word);
      assert(Settings::Load(word).enabled == prior);
    }
  }
  puts(
    "PASS failed On stays Off, failed Off stays On after reload, previous boot backup preserved"
  );
}
