#include "catch_amalgamated.hpp"
#include "weftforge/core/config.h"
#include "weftforge/core/filesystem.h"

TEST_CASE("filesystem atomic write and read roundtrip", "[unit]") {
  auto dir = wf::fs::make_temp_directory("wf_fs_test");
  REQUIRE(dir.ok());
  const std::string path = wf::fs::join_path(dir.value(), "nested/data.txt");

  REQUIRE(wf::fs::write_text_file_atomic(path, "weftforge-data").ok());
  REQUIRE(wf::fs::file_exists(path));
  REQUIRE_FALSE(wf::fs::file_exists(path + ".tmp"));

  auto content = wf::fs::read_text_file(path);
  REQUIRE(content.ok());
  REQUIRE(content.value() == "weftforge-data");

  auto size = wf::fs::file_size(path);
  REQUIRE(size.ok());
  REQUIRE(size.value() == 14);

  auto listing = wf::fs::list_directory(wf::fs::join_path(dir.value(), "nested"));
  REQUIRE(listing.ok());
  REQUIRE(listing.value().size() == 1);
  REQUIRE(listing.value()[0] == "data.txt");
}

TEST_CASE("filesystem missing file reports not found", "[unit][fault]") {
  auto content = wf::fs::read_text_file("/nonexistent/weftforge/missing.txt");
  REQUIRE_FALSE(content.ok());
  REQUIRE(content.error().code == wf::ErrorCode::NotFound);
}

TEST_CASE("filesystem binary roundtrip", "[unit]") {
  auto dir = wf::fs::make_temp_directory("wf_fs_bin");
  REQUIRE(dir.ok());
  const std::string path = wf::fs::join_path(dir.value(), "blob.bin");
  const std::vector<std::uint8_t> payload = {0, 1, 2, 250, 251, 252};
  REQUIRE(wf::fs::write_binary_file_atomic(path, payload).ok());
  auto read_back = wf::fs::read_binary_file(path);
  REQUIRE(read_back.ok());
  REQUIRE(read_back.value() == payload);
}

TEST_CASE("config parse sections and typed getters", "[unit]") {
  auto parsed = wf::Config::parse(
      "# comment\n"
      "title = Weftforge\n"
      "[time]\n"
      "game_rate = 12.0\n"
      "paused = false\n"
      "[world]\n"
      "chunk_size_m = 500\n");
  REQUIRE(parsed.ok());
  const wf::Config& config = parsed.value();
  REQUIRE(config.get_string("title", "") == "Weftforge");
  REQUIRE(config.get_double("time.game_rate", 1.0) == Catch::Approx(12.0));
  REQUIRE(config.get_bool("time.paused", true) == false);
  REQUIRE(config.get_int("world.chunk_size_m", 0) == 500);
  REQUIRE(config.get_int("world.missing", 7) == 7);
  REQUIRE(config.require_string("title").ok());
  REQUIRE_FALSE(config.require_string("nope").ok());
}

TEST_CASE("config parse error reports line", "[unit][fault]") {
  auto parsed = wf::Config::parse("good = 1\nbroken line here\n");
  REQUIRE_FALSE(parsed.ok());
  REQUIRE(parsed.error().code == wf::ErrorCode::ParseError);
  REQUIRE(parsed.error().message.find("line 2") != std::string::npos);
}

TEST_CASE("config serialize preserves sections and values", "[unit]") {
  wf::Config config;
  config.set("time.game_rate", "12.0");
  config.set("world.chunk_size_m", "500");
  config.set("plain", "3");
  const std::string serialized = config.serialize();
  REQUIRE(serialized.find("[time]") != std::string::npos);
  REQUIRE(serialized.find("[world]") != std::string::npos);
  REQUIRE(serialized.find("game_rate = 12.0") != std::string::npos);

  auto reparsed = wf::Config::parse(serialized);
  REQUIRE(reparsed.ok());
  REQUIRE(reparsed.value().get_double("time.game_rate", 0.0) == Catch::Approx(12.0));
  REQUIRE(reparsed.value().get_int("world.chunk_size_m", 0) == 500);
  REQUIRE(reparsed.value().get_int("plain", 0) == 3);
}
