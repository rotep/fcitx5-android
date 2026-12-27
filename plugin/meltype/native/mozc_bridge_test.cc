// SPDX-License-Identifier: GPL-3.0-or-later
#include "android/jni/mozc_bridge.h"
#include <chrono>
#include <future>
#include <thread>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

#define CHECK(x) do { if (!(x)) { std::cerr << "FAIL " #x << '\n'; std::exit(1); } } while (0)

std::string Ask(const std::string& line) {
  char* value = meltype_mozc_request(line.c_str());
  CHECK(value);
  std::string result(value);
  std::free(value);
  return result;
}

// Pause initialization with the engine lock held, without relying on sleeps.
std::promise<void> entered, resume;
bool pause_init = false;
void OnInitLockedForTest() {
  if (!pause_init) return;
  entered.set_value();
  resume.get_future().wait();
}

int main(int argc, char** argv) {
  CHECK(argc == 4);
  char version[128] = {};
  CHECK(Ask("R\t漢字").empty());
  CHECK(!meltype_mozc_init("/nonexistent/mozc.data", argv[2], version, sizeof version));
  CHECK(!meltype_mozc_request("R\t漢字"));
  CHECK(!meltype_mozc_init(argv[3], argv[2], version, sizeof version));
  CHECK(!meltype_mozc_init(argv[1], argv[2], version, 1));
  CHECK(!meltype_mozc_request("Rbad"));
  pause_init = true;
  std::thread init([&] {
    CHECK(meltype_mozc_init(argv[1], argv[2], version, sizeof version));
  });
  using namespace std::chrono_literals;
  CHECK(entered.get_future().wait_for(5s) == std::future_status::ready);
  auto reverse = std::async(std::launch::async, [] {
    for (int i = 0; i < 3; ++i) CHECK(Ask("R\t漢字").empty());
  });
  CHECK(reverse.wait_for(2s) == std::future_status::ready);
  reverse.get();
  resume.set_value();
  init.join();
  pause_init = false;
  std::cout << "PASS R during initialization x3" << std::endl;
  CHECK(*version && std::strcmp(version, "0.0.0"));
  std::cout << "PASS missing/corrupt/version " << version << std::endl;
  auto check = [](std::string reading, std::string word) {
    auto result = Ask("C\t\t" + reading);
    CHECK(result.starts_with(reading + "\037"));
    CHECK(("\037" + result + "\037").find("\037" + word + "\037") != std::string::npos);
    std::cout << "PASS C " << reading << " -> " << word << std::endl;
  };
  check("かんじ", "漢字");
  check("へんかん", "変換");
  check("にほんご", "日本語");
  std::string reading = "わたしはにほんじんです";
  auto clauses = Ask("C\t\t" + reading);
  CHECK(clauses.find('\036') != std::string::npos);
  std::string joined;
  for (size_t start = 0; ; ) {
    auto end = clauses.find('\036', start);
    auto unit = clauses.find('\037', start);
    CHECK(unit > start && unit < end && unit + 1 < clauses.size());
    joined += clauses.substr(start, unit - start);
    if (end == std::string::npos) break;
    start = end + 1;
  }
  CHECK(joined == reading);
  std::cout << "PASS multiple clauses " << joined << std::endl;
  CHECK(Ask("R\t漢字") == "かんじ");
  CHECK(Ask("C\t\t" + std::string(101, 'a')).empty());
  CHECK(Ask("C\t\t" + std::string(99, 'a') + "😀").empty());
  CHECK(Ask("D\tめるたいぷてすと\037芽瑠試験\037名詞") == "OK");
  CHECK(Ask("C\t\tめるたいぷてすと").starts_with("めるたいぷてすと\037\035芽瑠試験"));
  CHECK(Ask("R\t" + std::string(101, 'a')).empty());
  CHECK(Ask("D\tbad") == "NG");
  CHECK(Ask("D\t") == "OK");
  CHECK(Ask("C\t\tめるたいぷてすと").find("芽瑠試験") == std::string::npos);
  meltype_mozc_shutdown();
  CHECK(!meltype_mozc_request("R\t漢字"));
  CHECK(meltype_mozc_init(argv[1], argv[2], version, sizeof version));
  check("かんじ", "漢字");
  meltype_mozc_shutdown();
  std::cout << "PASS R 漢字 -> かんじ, UTF-16 limit, D OK/GS/NG/reset, shutdown\n";
}
