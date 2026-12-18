#!/bin/sh
# Fetch and build what Iron Hills links against, into deps/ (not kept in git):
#   tools/deps.sh mac   SDL3 for Apple Silicon Macs, macOS 26 and later  -> deps/sdl3-macos26  (needs cmake, ninja)
#   tools/deps.sh win   SDL3's mingw development package                -> deps/SDL3            (for make win)
#   tools/deps.sh web   SDL3 for WebAssembly                             -> deps/sdl3-web        (needs Emscripten)
# With no argument: mac and win.
set -e
cd "$(dirname "$0")/.."
mkdir -p deps && cd deps
V=3.4.18
src() {
    [ -f SDL3-$V.tar.gz ] || curl -sSfL --retry 3 -o SDL3-$V.tar.gz https://github.com/libsdl-org/SDL/releases/download/release-$V/SDL3-$V.tar.gz
    [ -d SDL3-$V ] || tar xzf SDL3-$V.tar.gz
}
COMMON="-G Ninja -DCMAKE_BUILD_TYPE=Release -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF"
mac() {
    src; rm -rf sdl-build sdl3-macos26
    cmake -S SDL3-$V -B sdl-build $COMMON -DCMAKE_OSX_DEPLOYMENT_TARGET=26.0 -DCMAKE_OSX_ARCHITECTURES=arm64 \
        -DSDL_SHARED=ON -DSDL_STATIC=OFF -DCMAKE_INSTALL_PREFIX="$PWD/sdl3-macos26"
    ninja -C sdl-build install
}
web() {
    src; rm -rf sdl-web sdl3-web
    emcmake cmake -S SDL3-$V -B sdl-web $COMMON -DSDL_SHARED=OFF -DSDL_STATIC=ON -DCMAKE_INSTALL_PREFIX="$PWD/sdl3-web"
    ninja -C sdl-web install
}
win() {
    f=SDL3-devel-$V-mingw.tar.gz
    [ -f $f ] || curl -sSfL --retry 3 -o $f https://github.com/libsdl-org/SDL/releases/download/release-$V/$f
    rm -rf SDL3 && mkdir SDL3 && tar xzf $f -C SDL3
}
case "$1" in
    mac) mac ;; win) win ;; web) web ;;
    "") mac; win ;;
    *) echo "usage: tools/deps.sh [mac|win|web]"; exit 1 ;;
esac
