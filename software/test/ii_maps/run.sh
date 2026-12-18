#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
build=$(mktemp -d "${TMPDIR:-/tmp}/phz-maps.XXXXXXXX")
trap 'rm -f "$build/directional" "$build/protocol" "$build/preset" "$build/follower" "$build/bridge" "$build/isolation" "$build/storage" "$build/storage.inc" "$build/LittleFS.h" "$build/SD.h"; rmdir "$build"' EXIT
for test in directional protocol preset follower bridge isolation; do
  "${CXX:-clang++}" -std=c++11 -pedantic -Wall -Wextra -Werror -O1 \
    -fsanitize=address,undefined -fno-sanitize-recover=all -Itest/ii_maps/fakes -Isrc \
    "test/ii_maps/$test.cpp" -o "$build/$test"
  "$build/$test"
done

# Build the production file routines without the unrelated USB and debug code.
sed -n '/^void clear_config()/,/^void listFiles(FS/{ /^void listFiles(FS/d; p; }' src/PhzConfig.cpp > "$build/storage.inc"
touch "$build/LittleFS.h" "$build/SD.h"
"${CXX:-clang++}" -std=c++17 -Wall -Wextra -Werror -O1 -D__IMXRT1062__ -DARDUINO_TEENSY41 \
  -fsanitize=address,undefined -fno-sanitize-recover=all -I"$build" -Isrc \
  test/ii_maps/storage.cpp -o "$build/storage"
"$build/storage"
