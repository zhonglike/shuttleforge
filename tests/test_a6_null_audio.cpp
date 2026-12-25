// A6 (2026-12-18): Null/software-mix wiring for the four carriers +
// streaming underrun accounting. D6-DEV offline evidence only; no device,
// no audible output claimed (B3 criteria, D6-DEVICE not established).
#include <algorithm>
#include <vector>

#include "catch_amalgamated.hpp"

#include "weftforge/framework/audio.h"

namespace fw = wf::framework;

TEST_CASE("a6: four carriers render cue via mixer to null backend", "[a6]") {
  for (const char* carrier : {"racing", "platformer2d", "full3d", "arpg"}) {
    fw::AudioClipData cue;  // mirrors assets/procedural/<carrier>/cue_sfx.wav
    cue.format = {48000, 1};  // 48 kHz mono, 0.35 s = 16800 frames
    cue.samples.assign(16800, 0.25f);
    fw::AudioMixer mixer;
    REQUIRE(mixer.add_bus({"master", 1.0f, false, false}).ok());
    REQUIRE(mixer.add_bus({"sfx", 0.8f, false, false}).ok());
    fw::AudioVoice voice;
    voice.id = carrier;
    voice.bus = "sfx";
    voice.clip = &cue;
    REQUIRE(mixer.add_voice(voice).ok());
    REQUIRE(mixer.play(carrier).ok());
    fw::NullAudioBackend backend;
    REQUIRE(backend.open({48000, 2}).ok());
    std::vector<float> out(4800 * 2, 0.0f);
    for (int block = 0; block < 3; ++block) {
      std::fill(out.begin(), out.end(), 0.0f);
      REQUIRE(mixer.render(out.data(), 4800, 48000).ok());
      REQUIRE(backend.submit(out.data(), 4800).ok());
    }
    REQUIRE(backend.submitted_frames() == 14400);
    REQUIRE(backend.peak_level() > 0.0);
    backend.close();
    REQUIRE(!backend.submit(out.data(), 1).ok());  // closed: named reject
  }
}

TEST_CASE("a6: stream underrun is counted, never silent", "[a6]") {
  fw::AudioStreamSource stream;
  stream.uri = "procedural/music.wav";
  REQUIRE(stream.validate().ok());
  stream.produce(48000);
  REQUIRE(stream.consume(48000) == 48000);
  REQUIRE(stream.consume(24000) == 0);
  REQUIRE(stream.underrun_frames == 24000);
  stream.produce(24000);
  REQUIRE(stream.consume(24000) == 24000);
  REQUIRE(stream.underrun_frames == 24000);  // history preserved
}
