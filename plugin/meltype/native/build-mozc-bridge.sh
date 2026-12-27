#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
# WSL2 Ubuntu x86_64, build-essential, python3, git, curl, unzip, perl.
set -euo pipefail
native=$(cd "$(dirname "$0")" && pwd)
src=${MELTYPE_SOURCE:-$HOME/work/meltype-upstream}
work=$src/android/.mozc-build
mozc=$work/mozc
sha=774bfc1e3e43623975ed8571d057e0b93af0158f
revision=a069a88d4cb5c011de0f9aebb6c149a1c808d904
[[ $(git -C "$src" rev-parse HEAD) == "$sha" && -z $(git -C "$src" status --porcelain) ]]
[[ $(cat "$src/android/mozc/MOZC_COMMIT") == "$revision" ]]
cache=$HOME/.cache/bazel
mkdir -p "$work" "$cache"
# Check the destination volume too (it backs the WSL virtual disk on Windows).
df -h "$work" "$cache" "$native"
for volume in "$work" "$cache" "$native"; do
    (( $(df -B1 --output=avail "$volume" | tail -1) >= 50 * 1024**3 )) ||
        { echo "Less than 50 GiB free: $volume" >&2; exit 1; }
done
exec 9>"$work/bridge.lock"
flock -n 9 || { echo "Bridge build already running" >&2; exit 1; }
stage=$(mktemp -d "$work/bridge.XXXXXXXX")
trap 'rm -rf -- "$stage"' EXIT
if [[ ! -d $mozc/.git ]]; then
    git init "$mozc"
fi
cd "$mozc"
git diff --cached --quiet ||
    { echo "Staged Mozc changes" >&2; exit 1; }
if [[ $(git rev-parse --verify -q HEAD || true) != "$revision" ]]; then
    dirty=$(git status --porcelain -uall)
    [[ -z $dirty ]] || { echo "Dirty Mozc checkout at another revision" >&2; exit 1; }
    git fetch --depth=1 https://github.com/google/mozc.git "$revision"
    git checkout --detach "$revision"
fi
[[ $(git rev-parse HEAD) == "$revision" ]]
# Only files fully regenerated below may differ between incremental runs.
dirty=$(git status --porcelain -uall -- . ':!src/MODULE.bazel' \
    ':!src/android/jni/BUILD.bazel' ':!src/data_manager/BUILD.bazel' \
    ':!src/data/dictionary_oss/BUILD.bazel' ':!src/data/dictionary_oss/dictionary_meltype.txt' \
    ':!src/android/jni/mozc_bridge.cc' ':!src/android/jni/mozc_bridge.h' \
    ':!src/android/jni/mozc_bridge_test.cc' ':!src/android/jni/meltype.map')
[[ -z $dirty ]] || { echo "Unexpected Mozc changes: $dirty" >&2; exit 1; }
cd src
# Pin Bazel directly, checking even warm cache hits before execution.
version=$(sed -n 's/^USE_BAZEL_VERSION=//p' .bazeliskrc)
[[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
name=bazel-$version-linux-x86_64
digest=$(awk -v name="$name" '$2 == name {print $1}' "$src/native/mozc/BAZEL_SHA256")
[[ $digest =~ ^[0-9a-f]{64}$ ]]
bazel=$work/$name
verified() {
    [[ -f $1 ]] && echo "$digest  $1" | sha256sum --check --status
}
if ! verified "$bazel"; then
    cached=$HOME/.cache/bazelisk/downloads/sha256/$digest/bin/bazel
    if verified "$cached"; then
        cp "$cached" "$stage/$name"
    else
        curl -fsSL "https://releases.bazel.build/$version/release/$name" -o "$stage/$name"
    fi
    verified "$stage/$name"
    chmod +x "$stage/$name"
    mv -f "$stage/$name" "$bazel"
fi
run_bazel() {
    local command=$1
    shift
    "$bazel" --output_user_root="$cache" "$command" --incompatible_strict_action_env "$@"
}
# Regenerate overlays from the pinned checkout on each run.
git show HEAD:src/MODULE.bazel |
  sed '/path = "\$WORKSPACE_ROOT\/third_party\/ndk\/android-ndk-r29",/a\    api_level = 26,' > MODULE.bazel
[[ $(grep -c 'api_level = 26,' MODULE.bazel) == 1 ]]
python3 build_tools/update_deps.py
grep -Fxq 'Pkg.Revision = 29.0.14206865' third_party/ndk/android-ndk-r29/source.properties
dict=data/dictionary_oss
git show HEAD:src/$dict/BUILD.bazel |
  perl -pe 's/^( *)"dictionary09\.txt",$/$&\n$1"dictionary_meltype.txt",/' > "$dict/BUILD.bazel"
[[ $(grep -c '"dictionary_meltype.txt"' "$dict/BUILD.bazel") == 1 ]]
python3 "$src/native/mozc/make-meltype-dictionary.py" --mozc-src "$PWD" --dictionaries "$src/dictionaries"
run_bazel build --jobs=8 --config oss_linux --config release_build //data_manager/oss:mozc.data
data=$(run_bazel cquery --config oss_linux --config release_build //data_manager/oss:mozc.data --output=files)
install -m644 "$data" "$stage/mozc.data"
cp "$native"/{mozc_bridge.cc,mozc_bridge.h,mozc_bridge_test.cc,meltype.map} android/jni/
git show HEAD:src/android/jni/BUILD.bazel > android/jni/BUILD.bazel
cat "$native/mozc_bridge.BUILD" >> android/jni/BUILD.bazel
git show HEAD:src/data_manager/BUILD.bazel |
  sed '/name = "dataset_reader",/a\    visibility = ["//android/jni:__pkg__"],' > data_manager/BUILD.bazel
host=(--config oss_linux --config release_build)
arm=(--config oss_android --config release_build)
run_bazel build --jobs=8 "${host[@]}" //android/jni:meltype_test
testdir=$stage/test
mkdir -p "$testdir/profile"
cp "$stage/mozc.data" "$testdir/corrupt"
chmod u+w "$testdir/corrupt"
python3 - "$testdir/corrupt" <<'PY'
import sys
with open(sys.argv[1], 'r+b') as f:
    f.seek(4096)
    byte = f.read(1)[0]
    f.seek(4096)
    f.write(bytes([byte ^ 1]))
PY
HOME="$testdir" bazel-bin/android/jni/meltype_test "$stage/mozc.data" "$testdir/profile" "$testdir/corrupt"

run_bazel build --jobs=8 "${arm[@]}" //android/jni:meltype.arm64
output=$(run_bazel cquery "${arm[@]}" //android/jni:meltype.arm64 --output=files)
bin=$PWD/third_party/ndk/android-ndk-r29/toolchains/llvm/prebuilt/linux-x86_64/bin
so=$stage/libmeltype_mozc.so
"$bin/llvm-strip" --strip-unneeded -o "$so" "$output"
elf=$("$bin/llvm-readelf" -W -h -l -d "$so")
grep -E 'Machine:|SONAME|NEEDED|^  LOAD ' <<< "$elf"
"$bin/llvm-readelf" -x .note.android.ident "$so" | grep -E '6f696400 1a000000'
grep -Eq 'Machine: +AArch64' <<< "$elf"
grep -Fq 'Library soname: [libmeltype_mozc.so]' <<< "$elf"
awk '/^  LOAD / {n++; if ($NF!="0x4000") exit 1} END {if (n!=3) exit 1}' <<< "$elf"
awk '/NEEDED/ {n++; if ($NF !~ /^\[lib(log|c|m|dl)\.so\]$/) exit 1} END {if (n!=4) exit 1}' <<< "$elf"
symbols=$("$bin/llvm-nm" -D --defined-only -j "$so" | LC_ALL=C sort)
echo "$symbols"
diff -u <(printf '%s\n' meltype_mozc_{init,request,shutdown}) - <<< "$symbols"

credits=data/installer/credits_en.html
grep -Fq 'Protocol Buffers is licensed as follows:' "$credits"
{ cat ../LICENSE; printf '\n\n'; cat "$credits"; } > "$stage/MOZC_NOTICES.txt"
main=$native/../src/main
destinations=("$main/jniLibs/arm64-v8a/libmeltype_mozc.so"
              "$main/assets/usr/share/fcitx5/meltype/mozc.data"
              "$main/resources/META-INF/meltype/MOZC_NOTICES.txt")
for dest in "${destinations[@]}"; do
    install -Dm644 "$stage/${dest##*/}" "$dest.tmp"
    mv -f "$dest.tmp" "$dest"
done
stat -c '%s %n' "${destinations[@]}"
sha256sum "${destinations[@]}"
df -h "$work" "$cache" "$native"
