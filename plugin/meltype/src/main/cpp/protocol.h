// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>
#include <vector>

namespace meltype {
using Json = nlohmann::json;

// Core counts UTF-16 units from the end. Fcitx preedit uses a byte
// offset, whereas committed text can only be navigated by Left events.
struct Cursor {
    int offset;
    int left;
};

inline Cursor cursor(const std::string &text, int back) {
    size_t pos = text.size();
    int left = 0;
    while (pos && back > 0) {
        auto end = pos--;
        while (pos && (text[pos] & 0xc0) == 0x80) --pos;
        back -= end - pos == 4 ? 2 : 1;
        ++left;
    }
    return {static_cast<int>(pos), left};
}

struct Edit {
    std::string text;
    int back;
};

struct Reply {
    bool consumed;
    bool japanese;
    std::vector<Edit> commits;
    Edit view;
};

inline Reply decode(const char *data) {
    if (!data) throw std::runtime_error("empty response");
    auto root = Json::parse(data);
    auto &result = root.at("result");
    auto &mode = root.at("state").at("languageMode");
    if (root.at("version") != 1 || (mode != "Japanese" && mode != "Alphanumeric") ||
        !result.at("commits").is_array()) throw std::runtime_error("invalid response");
    Reply reply{result.at("consumed").get<bool>(), mode == "Japanese", {}, {}};
    for (const auto &edit : result.at("commits")) {
        reply.commits.push_back({edit.at("text").get<std::string>(),
                                 edit.at("moveCaretBack").get<int>()});
    }
    const auto &view = result.at("view");
    if (!view.is_null()) {
        reply.view = {view.at("text").get<std::string>(), view.at("caretBack").get<int>()};
    }
    return reply;
}
} // namespace meltype
