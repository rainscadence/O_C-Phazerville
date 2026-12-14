#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
build=$(mktemp -d "${TMPDIR:-/tmp}/phz-maps.XXXXXXXX")
trap 'rm -f "$build/directional" "$build/protocol" "$build/preset" "$build/follower" "$build/bridge"; rmdir "$build"' EXIT
for test in directional protocol preset follower bridge; do
  "${CXX:-clang++}" -std=c++11 -pedantic -Wall -Wextra -Werror -O1 \
    -fsanitize=address,undefined -fno-sanitize-recover=all -Itest/ii_maps/fakes -Isrc \
    "test/ii_maps/$test.cpp" -o "$build/$test"
  "$build/$test"
done
