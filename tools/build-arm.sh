#!/usr/bin/env bash
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
sdk=${TTM_ARM_SDK:-/home/little/lab7-sdk}
tc="$sdk/gcc-linaro-5.5.0-2017.10-x86_64_arm-linux-gnueabihf"
export PATH="$tc/bin:$PATH"
test -x "$sdk/configure-build/bin/qmake"
network="$root/toolchain-libs"
test -f "$network/libQt5Network.so.5.12.9"
ln -sf libQt5Network.so.5.12.9 "$network/libQt5Network.so"
# qmake module metadata resolves the SDK link; repair it if an older copy moved.
ln -sf "$network/libQt5Network.so.5.12.9" "$sdk/configure-build/lib/libQt5Network.so"
mkdir -p "$root/build/arm" "$root/bin"
cd "$root/build/arm"
"$sdk/configure-build/bin/qmake" "$root/TTM.pro" \
 "QMAKE_LIBDIR+=$network $sdk/board-sysroot/usr/lib $sdk/board-sysroot/lib" \
 "QMAKE_LFLAGS+=-Wl,-rpath-link,$network -Wl,--sysroot=$sdk/board-sysroot -Wl,-rpath-link,$sdk/board-sysroot/usr/lib -Wl,-rpath-link,$sdk/board-sysroot/lib" \
 'QMAKE_RPATHDIR='
make -j4
cp ttm "$root/bin/ttm_arm"
arm-linux-gnueabihf-strip "$root/bin/ttm_arm"
arm-linux-gnueabihf-readelf -d "$root/bin/ttm_arm" > dependencies.txt
file "$root/bin/ttm_arm"
sha256sum "$root/bin/ttm_arm"
