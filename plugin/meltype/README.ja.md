# Fcitx5 Android 用 Meltype

[English](README.md)

Meltype は公式 F-Droid 版 Fcitx5 Android（versionCode 112）用の日本語入力プラグインです。
Android 8.0 以上（minSdk 26）の arm64-v8a 端末に対応します。
入力処理には .NET 11 NativeAOT でビルドした Meltype.Core を使います。
かな漢字変換には Mozc 24.11.oss を使います。

## インストールと設定

1. 公式 F-Droid 版 Fcitx5 Android（versionCode 112） をインストールします。
   Android のキーボード設定で Fcitx5 を有効にします。
2. [GitHub Releases](https://github.com/rotep/fcitx5-android/releases) から Meltype の arm64-v8a 用 APK を取得します。
   ダウンロードした APK を開き、インストールしてください。
3. Fcitx5 Android の設定で Meltype プラグインを有効にします。
   Fcitx5 を再起動し、入力方法に「Meltype」を追加します。
4. 文字入力欄で Fcitx5 に切り替え、Meltype を選びます。

## 入力方法

ローマ字で `nihongo` と入力してみてください。
ライブ変換がオンの場合は「日本語」、オフの場合は「にほんご」と表示されます。
オフの場合は Space で変換してください。
ライブ変換は設定値 `LiveConversion` で切り替えます。
このプラグインに専用の設定画面はありません。

- Space、Shift+Space、上下キーで候補を切り替えます。
- 複数の文節を変換するときは、左右キーで文節を移動します。
- Enter で確定します。画面上の候補をタップしても確定できます。
- 英語を自動判定します。パスワード欄では変換しません。

## 本体（versionCode 112） の既知の制限

変換キー（`KEYCODE_HENKAN`、214）には対応していません。Space を使ってください。

物理キーボードを使う場合は、変換候補の表示中に IME を連続で切り替えないでください。
待ち時間なし（0 ms）で切り替えを繰り返すと、本体が終了する場合があります。
切り替える前に入力を確定または取り消し、候補が消えるのを待ってください。

本体で発生する未処理の例外は `WindowManager$BadTokenException` です。

| 本体 `048f581c` | 発生箇所 |
| --- | --- |
| ソース | `CandidatesView.kt:181` |
| R8 難読化後のスタック | `CandidatesView.updatePosition(…:136)` |

プラグインから本体のウィンドウ処理は制御できません。

## ソースからのビルド

Linux x86_64 の ext4 上で作業します。
作業先、Bazel キャッシュ、出力先にはそれぞれ 50 GiB 以上の空きが必要です。
次のツールを用意してください。

- Git、Bash、build-essential、Python 3、curl、unzip、Perl、zlib1g-dev、gettext、extra-cmake-modules
- .NET SDK 11.0.101、JDK 17、Android SDK 36、Build Tools 36.1.0
- Android SDK 内の NDK r28c（28.2.13676358）と CMake 3.22.1

`ANDROID_HOME` を Android SDK の場所に設定します。
配布版を再現する場合は、サブモジュール取得前に該当リリースのコミットを選びます。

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

[Core のスクリプト](native/build-meltype-core.sh)は [Meltype 774bfc1e](https://github.com/meltype/Meltype/tree/774bfc1e3e43623975ed8571d057e0b93af0158f) を取得します。
既存の作業ツリーを使う場合は、同じコミットで未変更の状態にしてください。
[変換エンジンのスクリプト](native/build-mozc-bridge.sh)は [Mozc a069a88d](https://github.com/google/mozc/tree/a069a88d4cb5c011de0f9aebb6c149a1c808d904) を取得します。
Mozc 用の Bazel と NDK r29 も自動で取得します。
Gradle ラッパーでビルドした APK の出力先は次のとおりです。

`plugin/meltype/build/outputs/apk/release/`

未署名の APK はインストール前に署名してください。

## ライセンス

プラグインと Meltype.Core は [GPL-3.0-or-later](src/main/resources/META-INF/meltype/LICENSE) です。
Fcitx5 Android と plugin-base は [LGPL-2.1-or-later](src/main/resources/META-INF/meltype/LICENSE.LGPL-2.1) です。
[第三者通知](src/main/resources/META-INF/meltype/THIRD-PARTY-NOTICES.md)から各部品と辞書の利用条件を確認できます。
[Mozc の通知](src/main/resources/META-INF/meltype/MOZC_NOTICES.txt)を含む全文は APK 内の `META-INF/meltype/` にあります。
