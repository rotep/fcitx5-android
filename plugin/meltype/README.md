# Meltype for Fcitx5 Android

[日本語](README.ja.md)

Meltype adds Japanese input to **Fcitx5 Android (F-Droid, versionCode 112)**.
It requires Android 8.0 or later (minSdk 26) and an arm64-v8a device.
Meltype.Core runs as a .NET 11 NativeAOT library and uses Mozc 24.11.oss for kana-to-kanji conversion.

## Install and enable

1. Install Fcitx5 Android (F-Droid, versionCode 112). Enable Fcitx5 in Android's keyboard settings.
2. Download the Meltype arm64-v8a APK from [GitHub Releases](https://github.com/rotep/fcitx5-android/releases)
   and open it to install the plugin.
3. Enable the Meltype plugin in Fcitx5 Android settings. Restart Fcitx5 and add **Meltype** to the input methods.
4. Open a text field, switch to Fcitx5 and select Meltype.

## Type Japanese

Try typing `nihongo` in romaji. With live conversion on, you should see 日本語.
With it off, you should see にほんご. Press Space to convert it.
The `LiveConversion` setting controls this behavior. The plugin has no dedicated settings screen.

- Cycle through candidates with Space, Shift+Space or the up and down arrows.
- Move between segments with the left and right arrows when converting a phrase.
- Press Enter to commit, or tap a candidate on screen.
- Meltype detects English automatically and skips conversion in password fields.

## Known limitations in host versionCode 112

Use Space for conversion. The host does not support the Henkan key (`KEYCODE_HENKAN`, 214).

**Commit or cancel composition and wait for candidates to disappear before switching IMEs.**
With a physical keyboard, repeatedly switching IMEs without a delay (0 ms) while candidates are
visible can terminate the host. Host revision `048f581c` throws an unhandled
`WindowManager$BadTokenException` at `CandidatesView.kt:181`.
The R8-obfuscated stack shows `CandidatesView.updatePosition(…:136)`.
The plugin cannot control the host's candidate window.

## Build from source

Use Linux x86_64 on ext4. Allow at least 50 GiB free on each volume used for the work tree,
Bazel cache and output. Install the following tools.

- Git, Bash, build-essential, Python 3, curl, unzip, Perl, zlib1g-dev, gettext and extra-cmake-modules
- .NET SDK 11.0.101, JDK 17, Android SDK Platform 36 and Build Tools 36.1.0
- NDK r28c (28.2.13676358) and CMake 3.22.1 via the Android SDK manager

Set `ANDROID_HOME` to your Android SDK directory. To reproduce a release, check out its
commit before initializing the submodules.

```bash
git clone --branch plugin-meltype https://github.com/rotep/fcitx5-android.git
cd fcitx5-android
git submodule update --init --recursive
export BUILD_ABI=arm64-v8a NDK_VERSION=28.2.13676358 CMAKE_VERSION=3.22.1
export ANDROID_NDK_HOME="$ANDROID_HOME/ndk/$NDK_VERSION"
export MELTYPE_SOURCE="$PWD/../meltype-source"
bash plugin/meltype/native/build-meltype-core.sh
bash plugin/meltype/native/build-mozc-bridge.sh
bash gradlew :plugin:meltype:assembleRelease
```

The [Core script](native/build-meltype-core.sh) fetches
[Meltype 774bfc1e](https://github.com/meltype/Meltype/tree/774bfc1e3e43623975ed8571d057e0b93af0158f).
An existing checkout must be clean and at this revision.
The [bridge script](native/build-mozc-bridge.sh) fetches
[Mozc a069a88d](https://github.com/google/mozc/tree/a069a88d4cb5c011de0f9aebb6c149a1c808d904),
Bazel and NDK r29. The Gradle wrapper writes the APK to
`plugin/meltype/build/outputs/apk/release/`. Sign an unsigned APK before installing it.

## Licenses

The plugin and Meltype.Core use [GPL-3.0-or-later](src/main/resources/META-INF/meltype/LICENSE).
Fcitx5 Android and plugin-base use [LGPL-2.1-or-later](src/main/resources/META-INF/meltype/LICENSE.LGPL-2.1).
See the [third-party notices](src/main/resources/META-INF/meltype/THIRD-PARTY-NOTICES.md)
for library and dictionary terms, including the [Mozc credits](src/main/resources/META-INF/meltype/MOZC_NOTICES.txt).
The APK carries these files under `META-INF/meltype/`.
