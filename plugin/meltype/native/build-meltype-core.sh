#!/usr/bin/env bash
# Linux x86_64, .NET SDK 11.0.101, NDK r28c. Keep the checkout on ext4.
set -euo pipefail
plugin=$(cd "$(dirname "$0")/.." && pwd)
src=${MELTYPE_SOURCE:-$HOME/work/meltype-upstream}
sha=774bfc1e3e43623975ed8571d057e0b93af0158f
if [[ ! -e "$src" ]]; then
    git init "$src"
    git -C "$src" remote add origin https://github.com/meltype/Meltype
    git -C "$src" fetch --depth=1 origin "$sha"
    git -C "$src" checkout --detach "$sha"
fi
cd "$src"
[[ $(git rev-parse HEAD) == "$sha" && -z $(git status --porcelain) ]] ||
    { echo "Expected clean Meltype checkout at $sha" >&2; exit 1; }
ndk=${ANDROID_NDK_HOME:?Set ANDROID_NDK_HOME to NDK r28c}
grep -q 'Pkg.Revision = 28.2.13676358' "$ndk/source.properties"
bin=$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin
export PATH="$bin:$PATH" CC="$bin/aarch64-linux-android26-clang"
export CXX="$CC++"
# The pinned project supplies -soname and --hash-style=both at link time.
dotnet publish src/Meltype.Core.CApi/Meltype.Core.CApi.csproj -f net11.0 \
    -c Release -r linux-bionic-arm64 -p:PublishAot=true -p:NativeLib=Shared \
    -p:DisableUnsupportedError=true -p:PublishAotUsingRuntimePack=true -p:AndroidApiLevelMin=26
so=src/Meltype.Core.CApi/bin/Release/net11.0/linux-bionic-arm64/publish/libMeltypeNative.so
elf=$(llvm-readelf -h -d -l --dyn-syms "$so")
grep -Fq 'Library soname: [libMeltypeNative.so]' <<< "$elf"
grep -q AArch64 <<< "$elf"
awk '/^  LOAD / {n++; if ($NF!="0x4000") exit 1} END {if (!n) exit 1}' <<< "$elf"
dest=$plugin/src/main/jniLibs/arm64-v8a
mkdir -p "$dest"
cp "$so" "$dest/libMeltypeNative.so"
