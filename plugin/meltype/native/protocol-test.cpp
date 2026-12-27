// SPDX-License-Identifier: GPL-3.0-or-later
// Link Fcitx5Utils and build with -std=c++20 and the same nlohmann_json include directory as CMake.
#include "../src/main/cpp/protocol.h"
#include "../src/main/cpp/keys.h"
#include <cassert>
#include <iostream>

int main() {
    using namespace meltype;
    const auto [vk, character] = virtualKey(FcitxKey_Henkan);
    assert(vk == 0x1C && character == 0);
    std::cout << "FcitxKey_Henkan -> VK_CONVERT passed\n";
    const auto reply = decode(R"({"version":1,"state":{"languageMode":"Japanese"},"result":{"consumed":true,"commits":[{"text":"\u3042\ud83d\ude00","moveCaretBack":2}],"view":{"text":"a\u3042\ud83d\ude00","caretBack":3}}})");
    assert(reply.japanese && reply.consumed && reply.commits.size() == 1);
    assert(reply.commits[0].text == "あ😀");
    assert(cursor(reply.commits[0].text, 2).left == 1);
    const auto &text = reply.view.text;
    assert(cursor(text, reply.view.back).offset == 1);
    assert(cursor(text, 1).offset == 4);
    assert(cursor(text, 0).offset == 8);
    assert(cursor(text, 100).offset == 0);
    assert(cursor("", 1).offset == 0);
    assert(Json::parse(Json(text + "\"\\\n").dump()) == text + "\"\\\n");
    try { decode(nullptr); assert(false); } catch (const std::exception &) {}
    for (auto bad : {"{}", R"("\ud800")", "not json"}) {
        try { decode(bad); assert(false); } catch (const std::exception &) {}
    }
    std::string line;
    int count = 0;
    while (std::getline(std::cin, line)) {
        decode(line.c_str());
        ++count;
    }
    std::cout << "protocol tests passed, Core replies decoded: " << count << '\n';
}
