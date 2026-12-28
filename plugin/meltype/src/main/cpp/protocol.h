// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <fcitx-utils/textformatflags.h>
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

struct View : Edit {
    std::vector<std::string> clauses, items, notes;
    int selectedClause = -1, selected = -1;

    template<class Append>
    void format(Append append) const {
        using Flag = fcitx::TextFormatFlag;
        if (clauses.empty()) append(text, fcitx::TextFormatFlags(Flag::Underline));
        for (size_t i = 0; i < clauses.size(); ++i) {
            fcitx::TextFormatFlags flags = Flag::Underline;
            if (static_cast<int>(i) == selectedClause) flags |= Flag::HighLight;
            append(clauses[i], flags);
        }
    }
};

inline Json request(const std::string &id, const char *type, Json field,
                    Json key = nullptr, int index = -1) {
    Json event{{"version", 1}, {"type", type}, {"instance", id}, {"field", std::move(field)}};
    if (!key.is_null()) event["key"] = std::move(key);
    if (index >= 0) {
        event["index"] = index;
        event["commitThroughClause"] = true;
    }
    return event;
}

struct Reply {
    bool consumed;
    bool japanese;
    std::vector<Edit> commits;
    View view;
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
        auto &v = reply.view;
        v.text = view.at("text").get<std::string>();
        v.back = view.at("caretBack").get<int>();
        if (view.contains("clauses") && !view.at("clauses").is_null())
            view.at("clauses").get_to(v.clauses);
        v.selectedClause = view.value("selectedClause", -1);
        if (view.contains("candidates") && !view.at("candidates").is_null()) {
            const auto &list = view.at("candidates");
            list.at("items").get_to(v.items);
            v.selected = list.value("selected", -1);
            if (list.contains("notes")) {
                for (const auto &note : list.at("notes"))
                    v.notes.push_back(note.is_string() ? note.get<std::string>() : "");
            }
        }
    }
    return reply;
}
} // namespace meltype
