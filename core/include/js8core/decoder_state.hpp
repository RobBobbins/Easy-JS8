#pragma once

#include <cstdint>
#include <mutex>
#include <vector>

namespace js8core {

// Core decoder constants mirrored from legacy commons.h
constexpr int kJs8Nsps = 6192;
constexpr int kJs8NsMax = 6827;
constexpr int kJs8NtMax = 60;
constexpr int kJs8RxSampleRate = 12000;
constexpr int kJs8NumSymbols = 79;

struct DecodeParams {
  int utc = 0;
  int nfqso = 0;
  bool newdat = false;
  int nfa = 0;
  int nfb = 0;
  bool syncStats = false;
  int kin = 0;
  int kposA = 0;
  int kposB = 0;
  int kposC = 0;
  int kposE = 0;
  int kposI = 0;
  int kszA = 0;
  int kszB = 0;
  int kszC = 0;
  int kszE = 0;
  int kszI = 0;
  int nsubmodes = 0;
  // Deep decoding: also run the decoder steps that find more weak signals at
  // a measured higher risk of wrong messages (js8core-plus legacy_decoder.cpp).
  // Settings > Operation > Enable Deep Decoding.
  bool deep = false;
};

struct DecodeState {
  std::vector<std::int16_t> samples;  // size kJs8NtMax * kJs8RxSampleRate
  DecodeParams params;
  // Drift the ring alignment used at snapshot time; estimates must use this, not current drift.
  std::int64_t drift_ms_at_capture = 0;
  // Callsign hints, as 28-bit packed callsigns (protocol::varicode::
  // pack_callsign). A weak signal that fails every normal pass is tried again
  // as a directed frame to hint_own_call, from a hint_heard_calls station to
  // hint_own_call, or from a hint_heard_calls station. 0 / empty turns the
  // matching hints off. Bit 28 (kHintPortable) marks a "/P" callsign.
  std::uint32_t hint_own_call = 0;
  std::vector<std::uint32_t> hint_heard_calls;
  // Expected time offset (seconds, as the decoder reports it) of each
  // hint_heard_calls station in this capture: its last time with the clock
  // correction change since then applied. NaN, or no entry, when not known.
  std::vector<float> hint_heard_dt;
  // Heard stations with a stroked callsign other than "/P" (such as
  // N3VDY/QRP), as the 50-bit text their heartbeat, CQ or identity frame
  // carried (protocol::varicode::pack_alphanumeric50), and the expected
  // time offset of each (as hint_heard_dt). A weak signal that fails every
  // normal pass is tried again as such a frame with exactly that text.
  std::vector<std::uint64_t> hint_heard_texts;
  std::vector<float> hint_heard_text_dt;
};

constexpr std::uint32_t kHintPortable = 1u << 28;

struct SpectrumState {
  float savg[kJs8NsMax]{};
  float slin[kJs8NsMax]{};
};

}  // namespace js8core
