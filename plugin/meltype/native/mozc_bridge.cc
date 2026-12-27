// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Meltype Contributors
// Line protocol and session sequence adapted from Meltype Contributors (2026),
// LineMozcEngine.cs, MozcConverter.kt and MozcEngine.kt.
#include "android/jni/mozc_bridge.h"

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

#include "base/mmap.h"
#include "base/system_util.h"
#include "base/util.h"
#include "data_manager/data_manager.h"
#include "data_manager/dataset_reader.h"
#include "engine/engine.h"
#include "protocol/candidate_window.pb.h"
#include "protocol/commands.pb.h"
#include "protocol/config.pb.h"
#include "protocol/user_dictionary_storage.pb.h"
#include "session/session_handler.h"

#ifndef __ANDROID__
void OnInitLockedForTest();
#endif

namespace {
using namespace mozc::commands;
using mozc::Util;
using Dictionary = mozc::user_dictionary::UserDictionary;
using Clock = std::chrono::steady_clock;
using Answer = std::optional<std::string>;
constexpr char US = 31, RS = 30, GS = 29;
std::mutex mutex;
// Only the readiness hint is lock-free. All handler access stays serialized.
enum class State { Cold, Starting, Running, Unavailable };
std::atomic<State> state{State::Cold};
std::unique_ptr<mozc::SessionHandler> handler;
std::string profile;

bool Eval(Command& cmd) {
  return handler->EvalCommand(&cmd) &&
         cmd.output().error_code() == Output::SESSION_SUCCESS;
}

bool KeepCharacterForms(mozc::SessionHandler& engine) {
  Command get, set;
  get.mutable_input()->set_type(Input::GET_CONFIG);
  if (!engine.EvalCommand(&get) ||
      get.output().error_code() != Output::SESSION_SUCCESS ||
      !get.output().has_config()) return false;
  set.mutable_input()->set_type(Input::SET_CONFIG);
  auto* config = set.mutable_input()->mutable_config();
  *config = get.output().config();
  config->clear_character_form_rules();
  auto* rule = config->add_character_form_rules();
  rule->set_group("ア");
  rule->set_preedit_character_form(mozc::config::Config::FULL_WIDTH);
  rule->set_conversion_character_form(mozc::config::Config::FULL_WIDTH);
  return engine.EvalCommand(&set) && set.output().error_code() == Output::SESSION_SUCCESS;
}

Dictionary::PosType Pos(std::string_view name) {
  if (name == "名詞") return Dictionary::NOUN;
  if (name == "短縮よみ") return Dictionary::ABBREVIATION;
  if (name == "サジェストのみ") return Dictionary::SUGGESTION_ONLY;
  if (name == "固有名詞") return Dictionary::PROPER_NOUN;
  if (name == "人名") return Dictionary::PERSONAL_NAME;
  if (name == "姓") return Dictionary::FAMILY_NAME;
  if (name == "名") return Dictionary::FIRST_NAME;
  if (name == "組織") return Dictionary::ORGANIZATION_NAME;
  if (name == "地名") return Dictionary::PLACE_NAME;
  if (name == "名詞サ変") return Dictionary::SA_IRREGULAR_CONJUGATION_NOUN;
  if (name == "名詞形動") return Dictionary::ADJECTIVE_VERBAL_NOUN;
  if (name == "数") return Dictionary::NUMBER;
  if (name == "アルファベット") return Dictionary::ALPHABET;
  if (name == "記号") return Dictionary::SYMBOL;
  if (name == "顔文字") return Dictionary::EMOTICON;
  if (name == "副詞") return Dictionary::ADVERB;
  if (name == "連体詞") return Dictionary::PRENOUN_ADJECTIVAL;
  if (name == "接続詞") return Dictionary::CONJUNCTION;
  if (name == "感動詞") return Dictionary::INTERJECTION;
  if (name == "接頭語") return Dictionary::PREFIX;
  if (name == "助数詞") return Dictionary::COUNTER_SUFFIX;
  if (name == "接尾一般") return Dictionary::GENERIC_SUFFIX;
  if (name == "接尾人名") return Dictionary::PERSON_NAME_SUFFIX;
  if (name == "接尾地名") return Dictionary::PLACE_NAME_SUFFIX;
  if (name == "動詞ワ行五段") return Dictionary::WA_GROUP1_VERB;
  if (name == "動詞カ行五段") return Dictionary::KA_GROUP1_VERB;
  if (name == "動詞サ行五段") return Dictionary::SA_GROUP1_VERB;
  if (name == "動詞タ行五段") return Dictionary::TA_GROUP1_VERB;
  if (name == "動詞ナ行五段") return Dictionary::NA_GROUP1_VERB;
  if (name == "動詞マ行五段") return Dictionary::MA_GROUP1_VERB;
  if (name == "動詞ラ行五段") return Dictionary::RA_GROUP1_VERB;
  if (name == "動詞ガ行五段") return Dictionary::GA_GROUP1_VERB;
  if (name == "動詞バ行五段") return Dictionary::BA_GROUP1_VERB;
  if (name == "動詞ハ行四段") return Dictionary::HA_GROUP1_VERB;
  if (name == "動詞一段") return Dictionary::GROUP2_VERB;
  if (name == "動詞カ変") return Dictionary::KURU_GROUP3_VERB;
  if (name == "動詞サ変") return Dictionary::SURU_GROUP3_VERB;
  if (name == "動詞ザ変") return Dictionary::ZURU_GROUP3_VERB;
  if (name == "動詞ラ変") return Dictionary::RU_GROUP3_VERB;
  if (name == "形容詞") return Dictionary::ADJECTIVE;
  if (name == "終助詞") return Dictionary::SENTENCE_ENDING_PARTICLE;
  if (name == "句読点") return Dictionary::PUNCTUATION;
  if (name == "独立語") return Dictionary::FREE_STANDING_WORD;
  if (name == "抑制単語") return Dictionary::SUPPRESSION_WORD;
  return Dictionary::NOUN;
}

bool ReplaceDictionary(std::string_view records) {
  mozc::user_dictionary::UserDictionaryStorage storage;
  auto* dict = storage.add_dictionaries();
  dict->set_id(1);
  dict->set_name("Meltype");
  while (!records.empty()) {
    if (records.front() == RS) {
      records.remove_prefix(1);
      continue;
    }
    auto end = records.find(RS);
    auto fields = records.substr(0, end);
    auto first = fields.find(US);
    if (first == fields.npos || !first) return false;
    auto second = fields.find(US, first + 1);
    if (second == fields.npos || second == first + 1 ||
        fields.find(US, second + 1) != fields.npos) return false;
    auto* entry = dict->add_entries();
    entry->set_key(std::string(fields.substr(0, first)));
    entry->set_value(std::string(fields.substr(first + 1, second - first - 1)));
    entry->set_pos(Pos(fields.substr(second + 1)));
    if (end == records.npos) break;
    records.remove_prefix(end + 1);
  }
  const auto path = profile + "/user_dictionary.db";
  auto temporary = path + ".XXXXXX";
  int fd = mkstemp(temporary.data());
  if (fd < 0) return false;
  bool ok = storage.SerializeToFileDescriptor(fd) && fsync(fd) == 0;
  if (close(fd) || !ok || rename(temporary.c_str(), path.c_str())) {
    unlink(temporary.c_str());
    return false;
  }
  Command reload;
  reload.mutable_input()->set_type(Input::RELOAD_AND_WAIT);
  return Eval(reload);
}

size_t Units(std::u32string_view text) {
  size_t n = 0;
  for (char32_t c : text) n += c > 0xffff ? 2 : 1;
  return n;
}

std::string Digits(std::u32string text, char32_t from, char32_t to) {
  for (auto& c : text)
    if (c >= from && c <= from + 9) c = c - from + to;
  return Util::Utf32ToUtf8(text);
}

struct Session {
  const Clock::time_point deadline = Clock::now() + std::chrono::seconds(2);
  uint64_t id = 0;
  Output output;

  ~Session() {
    if (!id) return;
    Command cmd;
    cmd.mutable_input()->set_type(Input::DELETE_SESSION);
    cmd.mutable_input()->set_id(id);
    Eval(cmd);
  }

  bool Start() {
    Command cmd;
    cmd.mutable_input()->set_type(Input::CREATE_SESSION);
    if (!Eval(cmd)) return false;
    id = cmd.output().id();
    Input on;
    on.set_type(Input::SEND_COMMAND);
    on.mutable_command()->set_type(SessionCommand::TURN_ON_IME);
    on.mutable_command()->set_composition_mode(HIRAGANA);
    return id && Send(on);
  }

  bool Send(Input& input, const std::string& context = {}) {
    if (Clock::now() > deadline) return false;
    Command cmd;
    input.set_id(id);
    if (!context.empty()) input.mutable_context()->set_preceding_text(context);
    cmd.mutable_input()->Swap(&input);
    if (!Eval(cmd) || cmd.output().has_result()) return false;
    output.Swap(cmd.mutable_output());
    return Clock::now() <= deadline;
  }

  bool Key(KeyEvent::SpecialKey key, const std::string& context = {}) {
    Input input;
    input.set_type(Input::SEND_KEY);
    input.mutable_key()->set_special_key(key);
    return Send(input, context);
  }

  Answer Reverse(const std::u32string& text) {
    Input input;
    input.set_type(Input::SEND_COMMAND);
    input.mutable_command()->set_type(SessionCommand::CONVERT_REVERSE);
    input.mutable_command()->set_text(Digits(text, '0', U'０'));
    if (!Send(input)) return {};
    std::string result;
    for (const auto& seg : output.preedit().segment()) result += seg.key();
    return Digits(Util::Utf8ToUtf32(result), U'０', '0');
  }

  Answer Convert(const std::string& context, const std::u32string& text) {
    Input input;
    input.set_type(Input::SEND_COMMAND);
    auto* command = input.mutable_command();
    command->set_type(SessionCommand::UPDATE_COMPOSITION);
    command->add_composition_events()->set_composition_string(Util::Utf32ToUtf8(text));
    if (!Send(input, context) || !Key(KeyEvent::SPACE, context)) return {};

    // RIGHT replaces output. Preserve the original segmentation and top words.
    const auto preedit = output.preedit();
    size_t total = 0;
    for (const auto& seg : preedit.segment())
      total += Units(Util::Utf8ToUtf32(seg.key()));
    // CoreMozcCallbacks accepts only clauses that reconstruct the input.
    if (total != Units(text)) return "";
    size_t offset = 0;
    std::string result;
    for (int i = 0; i < preedit.segment_size(); ++i) {
      if (i && !Key(KeyEvent::RIGHT)) return {};
      const auto& seg = preedit.segment(i);
      if (i) result += RS;
      size_t start = offset;
      size_t remaining = Units(Util::Utf8ToUtf32(seg.key()));
      while (remaining && offset < text.size()) {
        size_t width = text[offset++] > 0xffff ? 2 : 1;
        if (width > remaining) return "";
        remaining -= width;
      }
      if (remaining) return "";
      result += Util::Utf32ToUtf8(text.substr(start, offset - start));
      const auto& words = output.all_candidate_words().candidates();
      bool user = false;
      for (const auto& word : words)
        if (word.value() == seg.value())
          for (auto attr : word.attributes()) user |= attr == USER_DICTIONARY;
      std::unordered_set<std::string> seen;
      auto append = [&](const std::string& word) {
        if (word.empty() || !seen.insert(word).second) return;
        result += US;
        if (seen.size() == 1 && user) result += GS;
        result += word;
      };
      append(std::string(seg.value()));
      for (const auto& word : words) append(std::string(word.value()));
    }
    return result;
  }
};

Answer ProcessLine(std::string_view line) {
  if (!Util::IsValidUtf8(line) || line.size() < 2 || line[1] != '\t') return {};
  auto body = line.substr(2);
  if (line[0] == 'D') return ReplaceDictionary(body) ? "OK" : "NG";
  bool reverse = line[0] == 'R';
  std::string context;
  if (!reverse) {
    auto tab = body.find('\t');
    if (line[0] != 'C' || tab == body.npos) return {};
    context = body.substr(0, tab);
    body.remove_prefix(tab + 1);
  }
  auto text = Util::Utf8ToUtf32(body);
  if (text.empty() || Units(text) > 100 ||
      std::any_of(text.begin(), text.end(), [](char32_t c) {
        return c < 32 || (c >= 127 && c <= 159);
      })) return "";
  Session session;
  if (!session.Start()) return {};
  Answer result = reverse ? session.Reverse(text) : session.Convert(context, text);
  if (Clock::now() > session.deadline) return {};
  return result;
}
}  // namespace

extern "C" int meltype_mozc_init(const char* data, const char* dir,
                                 char* version, size_t cap) try {
  std::lock_guard lock(mutex);
  if (handler) return 0;
  state = State::Starting;
  struct FinishInit {
    ~FinishInit() { state = handler ? State::Running : State::Unavailable; }
  } finish;
  if (!version || !cap) return 0;
  version[0] = 0;
  struct stat st;
  if (!data || !dir || stat(dir, &st) || !S_ISDIR(st.st_mode)) return 0;
#ifndef __ANDROID__
  OnInitLockedForTest();
#endif
  auto file = mozc::Mmap::Map(data, mozc::Mmap::READ_ONLY);
  if (!file.ok() || !mozc::DataSetReader::VerifyChecksum(file->string_view())) return 0;
  auto dm = mozc::DataManager::CreateFromFile(data);
  if (!dm.ok()) return 0;
  std::string v((*dm)->GetDataVersion());
  if (v.empty() || v == "0.0.0" || v.size() >= cap) return 0;
  profile = dir;
  mozc::SystemUtil::SetUserProfileDirectory(profile);
  auto engine = mozc::Engine::CreateEngine(*std::move(dm));
  if (!engine.ok()) return 0;
  auto next = std::make_unique<mozc::SessionHandler>(*std::move(engine));
  if (!KeepCharacterForms(*next)) return 0;
  handler = std::move(next);
  std::memcpy(version, v.c_str(), v.size() + 1);
  return 1;
} catch (...) {
  return 0;
}

extern "C" char* meltype_mozc_request(const char* line) try {
  if (!line) return nullptr;
  const bool reverse = line[0] == 'R' && line[1] == '\t';
  if (reverse) {
    const auto current = state.load();
    if (current == State::Cold || current == State::Starting)
      return static_cast<char*>(std::calloc(1, 1));
    if (current == State::Unavailable) return nullptr;
  }
  std::lock_guard lock(mutex);
  if (!handler) return nullptr;
  auto result = ProcessLine(line);
  if (reverse && !result) result = "";
  if (!result) return nullptr;
  auto* out = static_cast<char*>(std::malloc(result->size() + 1));
  if (out) std::memcpy(out, result->c_str(), result->size() + 1);
  return out;
} catch (...) {
  return nullptr;
}

extern "C" void meltype_mozc_shutdown() try {
  std::lock_guard lock(mutex);
  state = State::Unavailable;
  handler.reset();
} catch (...) {
  // No exceptions across the C ABI.
}
