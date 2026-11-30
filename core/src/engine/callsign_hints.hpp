#pragma once

// Callsign hints for the decoder: the operator's own callsign and the
// stations heard recently, as 28-bit packed callsigns with the "/P" flag in
// bit 28 (see DecodeState), and each heard station's last time offset.

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <limits>
#include <mutex>
#include <string>
#include <utility>

#include "js8core/decoder_state.hpp"
#include "js8core/engine.hpp"
#include "js8core/protocol/varicode.hpp"

namespace js8core {

class CallsignHints {
 public:
  using Clock = std::chrono::steady_clock;

  static constexpr int kFrameData = 4;
  static constexpr std::size_t kMaxHeard = 16;
  // Packed callsigns at or above this value stand for groups and
  // placeholders (such as @ALLCALL or a compound callsign), not stations.
  static constexpr std::uint32_t kFirstGroupCall = 37u * 36u * 10u * 27u * 27u * 27u;

  static bool valid_call(std::uint32_t packed) {
    return packed != 0 && packed < kFirstGroupCall;
  }

  // Own callsign. Empty, or one that does not fit a directed frame, turns
  // the own-callsign hints off. A "/P" callsign keeps its portable flag.
  void set_own(std::string const& callsign) {
    std::uint32_t packed = 0;
    bool portable = false;
    if (!callsign.empty() && !protocol::varicode::is_compound_callsign(callsign)) {
      packed = protocol::varicode::pack_callsign(callsign, &portable);
    }
    std::lock_guard<std::mutex> lock(mutex_);
    own_ = valid_call(packed) ? (packed | (portable ? kHintPortable : 0u)) : 0;
  }

  // Remembers the sending station of a decoded frame: the from callsign of a
  // directed frame, or the callsign of a heartbeat, CQ or compound frame,
  // with its "/P" flag and its time offset less the clock correction the
  // frame was captured with (drift_ms, DecodeState::drift_ms_at_capture).
  void note(events::Decoded const& decoded, Clock::time_point now,
            std::int64_t drift_ms = 0) {
    if ((decoded.type & kFrameData) != 0 || decoded.data.size() < 12) return;
    std::uint8_t rem = 0;
    std::uint64_t const value = protocol::varicode::unpack72bits(decoded.data, &rem);
    int const flag = static_cast<int>(value >> 61);
    std::uint32_t packed = 0;
    bool portable = false;
    if (flag == 3) {
      packed = static_cast<std::uint32_t>((value >> 33) & 0x0FFFFFFFu);
      portable = ((rem >> 7) & 1u) != 0;
    } else if (flag <= 2) {
      std::uint8_t type = 0;
      std::uint16_t number = 0;
      std::uint8_t bits3 = 0;
      auto const fields =
          protocol::varicode::unpack_compound_frame(decoded.data, &type, &number, &bits3);
      if (fields.empty() || fields.front().empty()) return;
      if (protocol::varicode::is_compound_callsign(fields.front())) {
        // A stroked callsign other than "/P" (such as N3VDY/QRP or
        // VK4/KD6XU) is sent as 50-bit text in a heartbeat or CQ frame
        // (type 0) or an identity frame (type 1). Kept as those exact bits.
        if (flag <= 1) note_text((value >> 11) & kText50Mask, now, decoded.xdt, drift_ms);
        return;
      }
      packed = protocol::varicode::pack_callsign(fields.front(), &portable);
    }
    if (!valid_call(packed)) return;

    Heard entry{packed | (portable ? kHintPortable : 0u), now,
                decoded.xdt - static_cast<float>(drift_ms) / 1000.0f};
    std::lock_guard<std::mutex> lock(mutex_);
    std::erase_if(heard_, [&](Heard const& old) {
      return (old.call & 0x0FFFFFFFu) == packed;
    });
    heard_.push_front(entry);
  }

  // Copies the hints into a decode task: own callsign, then up to kMaxHeard
  // stations heard within Js8Engine::kHintHeardMinutes, newest first, each
  // with the time offset expected at task.drift_ms_at_capture; and up to
  // kMaxHeard stroked callsigns heard within the same time, the same way.
  void fill(DecodeState& task, Clock::time_point now) {
    auto const cutoff = now - std::chrono::minutes(Js8Engine::kHintHeardMinutes);
    float const drift = static_cast<float>(task.drift_ms_at_capture) / 1000.0f;
    std::lock_guard<std::mutex> lock(mutex_);
    while (!heard_.empty() && heard_.back().when < cutoff) heard_.pop_back();
    task.hint_own_call = own_;
    task.hint_heard_calls.clear();
    task.hint_heard_dt.clear();
    for (auto const& entry : heard_) {
      if (task.hint_heard_calls.size() == kMaxHeard) break;
      task.hint_heard_calls.push_back(entry.call);
      task.hint_heard_dt.push_back(std::isfinite(entry.dt) ? entry.dt + drift
                                       : std::numeric_limits<float>::quiet_NaN());
    }
    while (!heard_texts_.empty() && heard_texts_.back().when < cutoff) heard_texts_.pop_back();
    task.hint_heard_texts.clear();
    task.hint_heard_text_dt.clear();
    for (auto const& entry : heard_texts_) {
      if (task.hint_heard_texts.size() == kMaxHeard) break;
      task.hint_heard_texts.push_back(entry.text);
      task.hint_heard_text_dt.push_back(std::isfinite(entry.dt) ? entry.dt + drift
                                            : std::numeric_limits<float>::quiet_NaN());
    }
  }

  static constexpr std::uint64_t kText50Mask = (std::uint64_t{1} << 50) - 1;

 private:
  void note_text(std::uint64_t text, Clock::time_point now, float xdt, std::int64_t drift_ms) {
    if (text == 0) return;
    HeardText entry{text, now, xdt - static_cast<float>(drift_ms) / 1000.0f};
    std::lock_guard<std::mutex> lock(mutex_);
    std::erase_if(heard_texts_, [&](HeardText const& old) { return old.text == text; });
    heard_texts_.push_front(entry);
  }

  struct Heard {
    std::uint32_t call;    // packed callsign, kHintPortable for "/P"
    Clock::time_point when;
    float dt;              // time offset less the clock correction, seconds
  };
  struct HeardText {
    std::uint64_t text;    // 50-bit text callsign as received
    Clock::time_point when;
    float dt;              // time offset less the clock correction, seconds
  };
  std::mutex mutex_;
  std::uint32_t own_ = 0;
  // Newest first.
  std::deque<Heard> heard_;
  std::deque<HeardText> heard_texts_;
};

}  // namespace js8core
