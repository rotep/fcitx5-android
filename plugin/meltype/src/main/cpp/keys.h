// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Meltype Contributors
// Adapted from linux/fcitx5/meltype.cpp at 774bfc1e3e43623975ed8571d057e0b93af0158f
#pragma once
#include <fcitx-utils/key.h>
namespace {
int specialKey(fcitx::KeySym sym) {
    // F13〜F24 (切り替えキーに登録したときだけ本体が使う。CapsLock のロックを切り替えずに CapsLock の位置で切り替えるには、CapsLock を割り当て直す)
    if (sym >= FcitxKey_F13 && sym <= FcitxKey_F24) return 0x7C + (sym - FcitxKey_F13);
    switch (sym) {
    case FcitxKey_Return: case FcitxKey_KP_Enter: return 0x0D;
    case FcitxKey_Tab: return 0x09;
    case FcitxKey_KP_Space: case FcitxKey_space: return 0x20;
    case FcitxKey_BackSpace: return 0x08;
    // NumLock を切ったテンキーも、専用のキーと同じにする (Windows と同じ。PageUp の無いキーボードで候補のページを送れる)
    case FcitxKey_Delete: case FcitxKey_KP_Delete: return 0x2E;
    case FcitxKey_Escape: return 0x1B;
    case FcitxKey_Left: case FcitxKey_KP_Left: return 0x25;
    case FcitxKey_Up: case FcitxKey_KP_Up: return 0x26;
    case FcitxKey_Right: case FcitxKey_KP_Right: return 0x27;
    case FcitxKey_Down: case FcitxKey_KP_Down: return 0x28;
    case FcitxKey_Home: case FcitxKey_KP_Home: return 0x24;
    case FcitxKey_End: case FcitxKey_KP_End: return 0x23;
    case FcitxKey_Page_Up: case FcitxKey_KP_Prior: return 0x21;
    case FcitxKey_Page_Down: case FcitxKey_KP_Next: return 0x22;
    case FcitxKey_F6: return 0x75;
    case FcitxKey_F7: return 0x76;
    case FcitxKey_F8: return 0x77;
    case FcitxKey_F9: return 0x78;
    case FcitxKey_F10: return 0x79;
    // 入力モードのキー (意味は本体が決める)
    case FcitxKey_Zenkaku_Hankaku: case FcitxKey_Hankaku: case FcitxKey_Zenkaku: return 0x19;
    case FcitxKey_Eisu_toggle: return 0xF0;
    case FcitxKey_Hiragana_Katakana: return 0x15;
    case FcitxKey_Henkan: return 0x1C;
    case FcitxKey_Muhenkan: return 0x1D;
    // CapsLock (切り替えキーに登録したときだけ本体が使う。ほかはアプリに通す)
    case FcitxKey_Caps_Lock: return 0x14;
    default: return 0;
    }
}

// テンキーの数字・記号の仮想キーコード (Windows の VK_NUMPAD0〜9・VK_MULTIPLY など)。文字と一緒に渡す。テンキーでなければ 0。
// 本体は、何も打っていないときのテンキーをそのまま通す (上の段の数字とは分ける: issue #460)
int keypadKey(fcitx::KeySym sym) {
    if (sym >= FcitxKey_KP_0 && sym <= FcitxKey_KP_9) return 0x60 + (sym - FcitxKey_KP_0);
    switch (sym) {
    case FcitxKey_KP_Multiply: return 0x6A;
    case FcitxKey_KP_Add: return 0x6B;
    case FcitxKey_KP_Separator: return 0x6C;
    case FcitxKey_KP_Subtract: return 0x6D;
    case FcitxKey_KP_Decimal: return 0x6E;
    case FcitxKey_KP_Divide: return 0x6F;
    default: return 0;
    }
}

// (仮想キーコード, 入力する文字)。文字を入力するキーの仮想キーコードは 0 (本体が文字から決める。テンキーだけは文字と一緒に渡す)。
// Meltype が扱わないキーなら両方 0。
std::pair<int, uint32_t> virtualKey(fcitx::KeySym sym) {
    if (int vk = specialKey(sym)) return {vk, vk == 0x20 ? 0x20u : 0u};
    if (int vk = keypadKey(sym)) {
        uint32_t c = fcitx::Key::keySymToUnicode(sym);
        return {c < 0x20 ? 0 : vk, c < 0x20 ? 0 : c};
    }
    uint32_t c = fcitx::Key::keySymToUnicode(sym);
    return {0, c < 0x20 ? 0 : c};
}
} // namespace
