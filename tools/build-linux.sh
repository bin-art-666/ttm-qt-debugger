#!/usr/bin/env bash
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
mkdir -p "$root/build/linux" "$root/build/tests" "$root/bin"
cd "$root/build/linux"
qmake "$root/TTM.pro"
make -j4
cp ttm "$root/bin/ttm_linux"
cd "$root/build/tests"
qmake "$root/tests/protocol_test.pro"
make -j4
./protocol_test
