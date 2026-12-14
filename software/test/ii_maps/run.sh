#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
build=$(mktemp -d "${TMPDIR:-/tmp}/phz-maps.XXXXXXXX")
trap 'rm -f "$build/directional" "$build/protocol" "$build/preset"; rmdir "$build"' EXIT
for test in directional protocol preset; do
  "${CXX:-clang++}" -std=c++11 -pedantic -Wall -Wextra -Werror -O1 \
    -fsanitize=address,undefined -fno-sanitize-recover=all -Isrc \
    "test/ii_maps/$test.cpp" -o "$build/$test"
  "$build/$test"
done
