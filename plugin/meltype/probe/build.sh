#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
bin="${ANDROID_NDK_HOME:?}/toolchains/llvm/prebuilt/linux-x86_64/bin"
export PATH="$bin:$PATH"
export CC="$bin/aarch64-linux-android26-clang"
export CXX="$CC++"
dotnet publish Probe.csproj -c Release -r linux-bionic-arm64
dest=../src/main/jniLibs/arm64-v8a
mkdir -p "$dest"
cp bin/Release/net11.0/linux-bionic-arm64/publish/libmeltype_p0b.so "$dest/"
