// SPDX-License-Identifier: GPL-3.0-or-later
// Link Fcitx5Utils and build with -std=c++20 and the same nlohmann_json include directory as CMake.
#include "../src/main/cpp/protocol.h"
#include "../src/main/cpp/keys.h"
#include "../src/main/cpp/runtime.h"
#include <thread>
#include <cassert>
#include <iostream>

namespace {
struct TestLibrary {
    static inline int starts = 0;
    void (*ready)() = nullptr;
    void start(void (*notify)()) {
        ++starts;
        ready = notify;
    }
};

struct TestHost {
    static inline int alive = 0;
    TestHost() { ++alive; }
    ~TestHost() { --alive; }
};

struct TestDispatcher {
    std::vector<std::function<void()>> queued;
    bool detached = false;
    void schedule(std::function<void()> task) {
        assert(!detached);
        queued.push_back(std::move(task));
    }
    void detach() { detached = true; }
};

void restartTest() {
    using Sink = meltype::EngineSink<TestDispatcher, TestHost>;
    int oldCalls = 0, newCalls = 0;
    auto start = [](int &calls) {
        auto sink = std::make_shared<Sink>();
        sink->host = std::make_unique<TestHost>();
        sink->current = 7;
        sink->deliver = [&calls](auto *, auto generation, auto, auto) {
            assert(generation == 7);
            auto reply = meltype::decode(R"({"version":1,"state":{"languageMode":"Japanese"},"result":{"consumed":true,"commits":[],"view":null}})");
            assert(reply.consumed && reply.japanese);
            ++calls;
        };
        Sink::activate(sink);
        return sink;
    };
    auto &runtime = meltype::processLibrary<TestLibrary>(&Sink::notify);
    auto old = start(oldCalls);
    std::thread worker(runtime.ready);
    worker.join();
    old->dispatcher.queued.at(0)();
    runtime.ready();
    old->stop();
    assert(TestHost::alive == 0 && old->current == 8);
    runtime.ready();
    auto &again = meltype::processLibrary<TestLibrary>(&Sink::notify);
    assert(&runtime == &again && TestLibrary::starts == 1);
    auto fresh = start(newCalls);
    old->dispatcher.queued.at(1)(); // queued before detach, same generation as fresh
    again.ready();
    assert(old->dispatcher.queued.size() == 2 && fresh->dispatcher.queued.size() == 1);
    old.reset();
    fresh->dispatcher.queued.at(0)();
    again.ready();
    auto pending = fresh->dispatcher.queued.at(1);
    fresh->stop();
    fresh.reset();
    pending();
    again.ready();
    assert(oldCalls == 1 && newCalls == 1 && TestHost::alive == 0);
    std::cout << "P2 restart, notification routing and stale delivery passed\n";
}
} // namespace

int main() {
    restartTest();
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
    assert(virtualKey(FcitxKey_space).first == 0x20);
    assert(virtualKey(FcitxKey_KP_Space).second == 0x20);
    assert(virtualKey(FcitxKey_Left).first == 0x25);
    assert(virtualKey(FcitxKey_Right).first == 0x27);
    auto event = request("7", "CandidateClicked", {{"showTypingCandidates", true}}, nullptr, 10);
    assert(event.at("index") == 10 && event.at("commitThroughClause") == true);
    assert(event.at("type") == "CandidateClicked" && !event.contains("key"));
    auto finished = request("7", "ConversionFinished", Json::object());
    assert(finished.at("type") == "ConversionFinished" && !finished.contains("index"));
    assert(!finished.contains("commitThroughClause") && finished.at("instance") == "7");
    auto root = Json::parse(R"({"version":1,"state":{"languageMode":"Japanese"},
        "result":{"consumed":false,"commits":[],"view":{"text":"日本語😀","caretBack":2,
        "clauses":["日本","語😀"],"selectedClause":1,
        "candidates":{"items":["語","五"],"notes":[null,"数字"],"selected":1}}}})");
    auto view = decode(root.dump().c_str()).view;
    assert(view.items.size() == 2 && view.items[1] == "五" && view.selected == 1);
    assert(view.notes[0].empty() && view.notes[1] == "数字");
    assert(cursor(view.text, view.back).offset == 9);
    using Flag = fcitx::TextFormatFlag;
    std::vector<fcitx::TextFormatFlags> formats;
    std::string rendered;
    auto append = [&](const auto &part, auto flags) {
        rendered += part;
        formats.push_back(flags);
        assert(flags.test(Flag::Underline));
    };
    view.format(append);
    assert(rendered == view.text && formats.size() == 2);
    assert(!formats[0].test(Flag::HighLight) && formats[1].test(Flag::HighLight));
    root["result"]["view"]["clauses"] = Json::array();
    root["result"]["view"]["candidates"] = nullptr;
    view = decode(root.dump().c_str()).view;
    formats.clear();
    rendered.clear();
    view.format(append);
    assert(formats.size() == 1 && !formats[0].test(Flag::HighLight) && rendered == view.text);
    assert(view.items.empty() && view.selected == -1);
    root["result"]["view"] = nullptr;
    view = decode(root.dump().c_str()).view;
    assert(view.text.empty() && view.items.empty() && view.clauses.empty());
    std::cout << "P2 clauses, cursor, candidates, clear and events passed\n";
    std::string line;
    int count = 0;
    while (std::getline(std::cin, line)) {
        decode(line.c_str());
        ++count;
    }
    std::cout << "protocol tests passed, Core replies decoded: " << count << '\n';
}
