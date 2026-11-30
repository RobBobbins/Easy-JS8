#include "js8core/decoder.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <string>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

#include <Eigen/Dense>
#define POCKETFFT_CACHE_SIZE 1000000
#include "pocketfft/pocketfft_hdronly.h"

#include "js8core/compat/numbers.hpp"
#include "js8core/protocol/constants.hpp"
#include "js8core/protocol/costas.hpp"
#include "js8core/protocol/varicode.hpp"

#include "decoder_tables.hpp"
#include "ldpc.hpp"

namespace js8core {

using dec_data = DecodeState;
using EventEmitter = std::function<void(events::Variant const&)>;
using namespace decoder::data;

namespace {

using namespace decoder::data;

using shape_t = std::vector<std::size_t>;
using stride_t = std::vector<std::ptrdiff_t>;

constexpr std::ptrdiff_t kComplexStride =
    static_cast<std::ptrdiff_t>(sizeof(std::complex<float>));
constexpr std::ptrdiff_t kFloatStride = static_cast<std::ptrdiff_t>(sizeof(float));
constexpr std::complex<float> kZero{0.0f, 0.0f};

// Ordered statistics decoding limits, set on synthetic Normal-speed signals
// and noise-only audio (2026-11-18): order 2, at least 9 of 21 Costas tones
// matching, and a discrepancy of at most 6.5% of the total |LLR|. The
// last-try passes (8 to 10) also search 3 and 4 flips through the
// preprocessing rules (ldpc.cpp).
constexpr int kOsdOrder = 2;
constexpr int kOsdMinSyncMatches = 9;
// Without deep decoding, the 3-tone last try (pass 10) needs one more Costas
// tone. On 2026-11-19 test sets (fading, fade-free, 60 overlapping signals
// per file) it gave 2 right and 2 wrong messages at exactly 9, while the
// 1-tone last try gave 21 right and none wrong at 9. Four events only.
constexpr int kBlockOsdMinSyncMatches = 10;
constexpr float kOsdMaxDiscrepancy = 0.065f;
// A last-try answer must also beat the runner-up candidate by at least 0.25%
// of the total |LLR| (Forney's test, approximated with the runner-up).
// Measured 2026-11-19 on six test sets (fading, fade-free, 60 overlapping
// signals per file; two seeds each): 0.2% gave about 41% fewer last-try
// results reaching the CRC check (each a 1 in 4,096 chance of a wrong
// message) for 1.6% fewer messages. With the refined search below, 0.25%
// gives more messages and fewer such results than the decoder before it at
// 0.2% (Normal 2,966 against 2,907 messages, 2,867 against 3,159 results;
// Deep 3,108 against 3,061, 4,425 against 5,068).
constexpr float kOsdMinRunnerUpGap = 0.0025f;
// A last-try answer (passes 8 to 11) is refused when a different frame was
// already reported within 3 Hz and 0.05 s of it in this period: there it is
// the leftover of that frame's subtraction read as a new frame. The same frame
// decoded again at its own spot is still accepted, because its second
// subtraction helps the decodes after it. Measured 2026-11-23 on real-style
// traffic (research note, S131 and S132): on the 48 sets of seed 2101 it
// removed the 9 wrong frames the 3-symbol subtraction window added and
// changed none of 393,902 right frames; on 24 fresh sets (seed 2102) wrong
// frames 14 to 8 (Deep 53 to 35), none of 226,539 right frames changed
// (Deep 231,257).
constexpr float kLastTryNearHz = 3.0f;
constexpr float kLastTryNearSeconds = 0.05f;
// A frame that passes the CRC check is still refused, at every pass and for
// callsign hints, when no unpacker reads it: fast data when type bit 4 is
// set, else data, heartbeat, compound or directed (JS8Call-improved's order).
// Such a frame would be shown as its 12 raw characters. Measured 2026-11-24
// and 2026-11-25 (research note, S142 and S143): 0 of 18,500 live frames that
// 2 or more decoders agreed on and 0 of 23,004 right test-set frames are
// unreadable; 33.5% of random frames are. On the 48 real-style sets wrong
// frames 13 to 9 (Deep 25 to 12), no right frame lost, Deep 1 right frame
// gained where a refused wrong frame had stood.
bool frame_readable(std::array<std::int8_t, 87> const& payload) {
  namespace vc = js8core::protocol::varicode;
  std::string const frame = decoder::decode_message(payload);
  int const type = (payload[72] << 2) | (payload[73] << 1) | payload[74];
  if (type & 4) return !vc::unpack_fast_data_message(frame).empty();
  if (!vc::unpack_data_message(frame).empty()) return true;
  std::uint8_t kind = 0;
  std::uint8_t bits3 = 0;
  bool alt = false;
  if (vc::unpack_heartbeat_message(frame, &kind, &alt, &bits3).size() >= 2) return true;
  kind = 0;
  bits3 = 0;
  std::uint16_t num = 0;
  if (vc::unpack_compound_message(frame, &kind, &num, &bits3).size() >= 2) return true;
  kind = 0;
  return !vc::unpack_directed_message(frame, &kind).empty();
}
// Second start time per frequency (2026-11-24). The candidate search keeps
// each frequency bin's best-scoring start time; on a fading frame that one can
// be wrong and the right one comes second. Each bin therefore also offers its
// best local peak at least kSecondStartMinSteps steps (1 symbol) from its best
// start time. These are picked after the ordinary candidates, with the same
// sync minimum and candidate limit, and dropped where a picked candidate
// within az Hz already starts within kSecondStartMinSteps steps. On the four
// Fast-speed fading sets of real-style traffic, all 467 frames it gained came
// from a second start time within 0.03 s of the true start, while the best
// start time was 0.3 to 5 s off.
constexpr int kSecondStartMinSteps = kStepsPerSymbol;
// Leftover pass (2026-11-24): after the ordinary passes, one more candidate
// search on the audio left after subtraction, taking only candidates that
// score from kLeftoverSyncShare x kMinSync up to (not including) kMinSync, no
// subtraction, and no last try (passes 8 to 11): on real-style traffic the
// last try there made 24 wrong frames for 792 right ones, every other pass 0
// wrong for 2,561 right. With the second start time, 48 real-style sets:
// whole messages 138,380 to 140,624 of 268,800 (+1.6%), wrong frames 12 to
// 13; decode time +13% to +129%. Research note, section 14, "Lead 3 tested"
// (S140).
constexpr float kLeftoverSyncShare = 0.8f;
// The last try orders its search by a short, damped re-run of belief
// propagation on the same evidence instead of the evidence alone (Zhang, Yue,
// Li, Vucetic, arXiv 2306.00443, 2023): floor(girth / 4) + 1 = 3 rounds for
// this code's girth of 8. Candidates are still scored against the evidence.
constexpr int kRefineRounds = 3;
constexpr float kRefineFeedback = 0.6f;
// Fast fading (frequency spread near or above the 6.25 Hz tone spacing)
// spreads each tone's power onto its neighbours, and JS8 maps bits straight
// to tone numbers (no Gray code), so a misread neighbour costs up to 3 bits.
// The spread reading scores each tone by its own power and its neighbours',
// weighted t / (1 + t) / noise with t measured on the 21 known sync tones (the
// standard detector for a Rayleigh-faded tone of known spread; WSJT-X's Q65
// fast-fading decoder uses the same form). Bits are summed over all 8 tones.
// Pass 7 tries belief propagation with iterative demapping on it for every
// candidate that failed the 3-tone reading (2026-11-20). Pass 11 is a last
// try on it, run only when the sync tones show spread (neighbour signal at
// least kSpreadMinShare of the centre's) and kSpreadMinSync sync tones are
// read right by the spread reading. Measured 2026-11-19 and 2026-11-20, see
// the research note.
constexpr float kSpreadMinShare = 0.2f;
constexpr int kSpreadMinSync = 9;
// Deep only: pass 11's search is ordered with iterative demapping when a
// symbol has at least this many samples (tones 10 Hz apart or closer). On
// 10 Hz fading (2026-11-20) it added 9 of 587 messages at Normal speed and 2
// at Fast, for 5.6% and 1.4% more wrong-message chances there; at Turbo
// (tones 20 Hz apart) it added none.
constexpr int kSpreadDemapMinSymbolSamples = 1200;
// The plain spread reading's tone scores are multiplied by this factor
// (2026-11-22): 1.4 in Normal mode, 2.5 in Deep. Measured against known bits,
// the reading was 1.4 times too timid on fade-free audio (the factor at which
// it carries the most information; Wu, El-Khamy, Lee and Kang, IEEE WCNC
// 2013), and belief propagation with iterative demapping decodes more with a
// bolder reading still. Normal mode at 1.4: 26,402 against 26,049 messages of
// 53,286 sent over all four speeds (+1.4%), crowded-band time +2%. At 2.5:
// +2.1%, wrong messages 3 against 4, crowded-band time +11%, so 2.5 is for
// Deep only (Normal speed +2.0%, Fast, Turbo and Slow +1.0% to +1.1%, the
// same wrong messages, crowded-band time +9%). The wide spread reading is not
// scaled: at 1.4 and above the 10 Hz fading sets lost messages. See the
// research note, section 13.
constexpr double kSpreadBoldness = 1.4;
constexpr double kSpreadBoldnessDeep = 2.5;

// Wide spread reading (2026-11-20), tones 6.25 Hz apart or closer (Normal and
// Slow): the signal is cut out again kWideExtraTones wider on each side, and
// each tone is scored from the bins up to kWideReach tones away, weighted
// t / (1 + t) / noise with t measured on the sync tones and the noise from
// bins at least kWideReach + 2 tones away. It replaces the spread reading
// when its own neighbour share is at least kWideMinShare. On 10 Hz fading it
// added 33% to 38% more messages, with fewer wrong-message chances; at Fast
// (tones 10 Hz apart) it lost messages. See the research note.
//
// The reach is the same in Hz at Normal and Slow, 12.5 Hz each side: 2 tones
// at Normal, 4 at Slow (tones 3.125 Hz apart). WSJT-X's Q65 likewise sizes its
// fast-fading window from spread times symbol time. With reach 2 at Slow, 10 Hz
// fading decoded nothing; reach 4 decoded 51 of 800 on fresh sets with no loss
// elsewhere (2026-11-19). At Normal speed, reach 4 was worse than 2.
constexpr int kWideMinSymbolSamples = 1920;
constexpr int kWideLongSymbolSamples = 3840;
constexpr double kWideMinShare = 0.2;
template <typename Mode>
inline constexpr int kWideReach = Mode::nsps >= kWideLongSymbolSamples ? 4 : 2;
template <typename Mode>
inline constexpr int kWideExtraTones = kWideReach<Mode> + 2;
template <typename Mode>
inline constexpr int kWideLow = -1 - kWideExtraTones<Mode>;          // lowest bin, tones
template <typename Mode>
inline constexpr int kWideHigh = kToneRows + kWideExtraTones<Mode>;  // highest bin, tones
template <typename Mode>
inline constexpr int kWideBins = kWideHigh<Mode> - kWideLow<Mode> + 1;

// Fit smoothing and weak-sync rescue (2026-11-20), Normal and Slow speeds
// (kWideMinSymbolSamples). Under fast fading a sync tone's power spreads onto
// its neighbours, so the time and frequency fit, which scores each sync tone
// in one bin, goes wrong, and the 6-sync-tone check drops signals whose fit
// is right. Smoothing: the fit's score is summed over the whole sync pattern
// shifted by -2 to +2 tones, weighted 1, 4, 6, 4, 1 (2 passes of WSJT-X's
// 1-2-1 filter, smo121, as its Q65 decoder smooths before sync). Normal mode
// redoes the fit smoothed when the sync score 1 tone either side is at least
// kFitSmoothShare of the score at the fitted point. Deep instead decodes each
// candidate with the plain fit first and, if that fails, once more with the
// smoothed fit, as WSJT-X's Q65 decoder retries fits and keeps the first
// decode that passes the CRC. Rescue: a candidate with 6 or fewer sync tones
// read right goes on if the spread reading reads at least kWeakSyncMinSpread
// right. Measured on 10 Hz fading: Normal mode +11% at Normal speed and
// 49 -> 68 of 800 at Slow, with no losses; Deep also +5.9% on ordinary sets,
// at 1.9 times the wrong-message chances and 1.6 times the crowded-band time.
// See the research note.
constexpr int kFitSmoothReach = 2;
constexpr std::array<double, 2 * kFitSmoothReach + 1> kFitSmoothWeights{
    0.0625, 0.25, 0.375, 0.25, 0.0625};
constexpr double kFitSmoothShare = 0.5;
constexpr int kWeakSyncMinSpread = 7;

// Local-noise retry (2026-11-26). A candidate that fails every pass, with at
// least kLocalNoiseMinSync of its 21 sync tones matching, is decoded once more
// with each data symbol's readings divided by the local noise: per symbol the
// median power of the 7 tones other than the strongest, averaged over that
// symbol and the kLocalNoiseReach symbols each side within its data half. The
// retry uses its own copy of the pass-5 rescue allowance. Measured on 1,045
// live Normal periods: +30 frames (23 that no decoder got), 0 lost; on the 48
// real-traffic sets +313 right frames, wrong 9 -> 10, 2 right frames lost;
// in Deep +224 right frames, wrong 12 -> 12, 8 right frames lost.
// See the research note, section 17.
constexpr int kLocalNoiseMinSync = 14;
constexpr int kLocalNoiseReach = 1;

// Tone-noise retry (2026-11-28). The readings above score every tone of a
// symbol against one noise level. With interference on one or a few of the 8
// tones, or a noise burst on some symbols, the hit tones give a few large,
// wrong bit scores that stall belief propagation (research note, section 19).
// A candidate with at least kOsdMinSyncMatches of its 21 sync tones matching
// that fails every pass (local-noise retry included) is decoded once more
// after the passes, on the audio they leave, with no subtraction: belief
// propagation only, with each tone scored against its own noise level, the
// median power of that tone over the frame (the known sync tone left out),
// and every symbol's level raised when a burst hits it. It runs only when
// one tone's noise is at least kToneNoiseSpread times another's or a burst
// hits a data symbol, at most kToneNoiseTries times per period and speed.
// Run inside the passes instead, a weak frame found this way was subtracted
// while stronger frames still overlapped it, and two of those were lost.
// Idea from JS8Core's adaptive whitening (bcea46c, MIT).
constexpr double kToneNoiseSpread = 2.5;
constexpr int kToneNoiseTries = 4;

// Neighbour re-subtraction (2026-11-29). The passes subtract each decoded
// frame with a smoothing window of kFilterSymbols symbols, which averages out
// noise but follows a fading signal slowly; what a strong fading signal leaves
// behind can hide a weak frame next to it. In every sort of the live misses
// the largest group decoded with a window of kFilterLength samples instead
// (research note, sections 15 and 19). Most of those frames show too few sync
// tones next to the strong frame's leftover to be a candidate at all. So after
// the passes every subtraction of a frame at kResubtractMinSnr or stronger is
// put back and done again, in the same order, with the kFilterLength window
// (a weaker frame leaves too little behind; on the live clips of 2026-11-29,
// 123 of the round's 129 frames sat next to a frame at -10 dB or stronger,
// and 1,632 of 4,054 subtracted frames were that strong). Candidates are
// searched for again, and those within kResubtractTones tone steps of such a
// frame (their tones overlap) are decoded, strongest first, at most
// kResubtractTries per period and speed, with no further subtraction. The
// audio is restored afterwards. Not at Turbo, whose window is kFilterLength
// already.
constexpr int kResubtractTones = 8;
constexpr int kResubtractTries = 50;
constexpr float kResubtractSkipSeconds = 0.1f;
constexpr float kResubtractMinSnr = -10.0f;

// Whole-message matching for heartbeat replies (2026-11-28), WSJT-X a7
// style. After the hint round, each candidate that failed with at least
// kListMinSync of its 21 sync tones matching is scored against every frame
// "<heard station>: <answered station> HEARTBEAT SNR nn": the heard stations
// the engine passes (DecodeState::hint_heard_calls), the stations answered by
// heartbeat replies decoded this period, the 62 SNR values. A frame's score
// is the share of the reading's total strength that disagrees with it, the
// smaller of the 1-tone and the 3-tone reading's. The best frame is kept
// when its score is at most kListMaxShare and the runner-up's is at least
// kListMinRunnerUp times larger. No LDPC decode, and the CRC gives no
// protection: every listed frame is a valid frame. Limits from the test of
// 2026-11-22: 50,000 replies from stations not on the list (69,088 signals
// scored, the worst case: only the sender and the SNR differ), 0 false
// matches. See the research note, sections 13 and 19.
constexpr int kListMinSync = 7;
constexpr float kListMaxShare = 0.16f;
constexpr float kListMinRunnerUp = 1.5f;

// Answered-station hint (2026-11-27). A heartbeat reply reads
// "<sender>: <answered station> HEARTBEAT SNR nn", so every directed frame
// with the HEARTBEAT SNR command decoded in a period names a station being
// answered. After the ordinary passes, each candidate that failed with at
// least kOsdMinSyncMatches of its 21 sync tones matching is tried once more
// on the audio left after subtraction, with one hint per answered station and
// nothing else: the frame type, the answered station, the command and the
// flags are fixed (41 of 87 bits); the sender, the SNR and the CRC bits are
// decoded from the audio. A result must keep the hint, pass the CRC, be
// readable, stay within kHintMaxDiscrepancy, and not sit where a different
// frame was already reported. Normal mode uses belief propagation only, on
// the 1-tone and the 3-tone reading; Deep uses belief propagation on the
// 1-tone reading and the last try on both. Measured on 1,441 live Normal
// periods: Normal mode +110 frames on 3,664 (+3.0%), none lost, no hint
// result failed the CRC check; Deep +184 on 3,728 (+4.9%), none lost, 698
// hint results failed the CRC check (each a 1 in 4,096 chance of a wrong
// frame). See the research note, section 18.
constexpr int kHeartbeatSnrCommand = 29;

// Frame read length (2026-11-22). The channel holds ds_fft_out samples, but
// the decoder read only payload_samples (79 symbols) counted from the start of
// the period. A frame starts start_seconds plus its time offset into the
// period, so its last symbols read as silence: at Normal speed and a 0.3 s
// offset, 5 of the 21 sync tones; above about 0.62 s, data tones too. WSJT-X
// FT8 (ft8b, sync8d) and JS8Call-improved v3.0.3 read to 2,812 samples (its
// file-level NP2, used at every speed), capped here at the channel length.
// Normal, Fast and Turbo only. Measured on the test sets: messages +4.5%
// (Normal speed), +5.1% (Fast), +17.2% (Turbo), real-style traffic +1.1%;
// wrong-message chances 4% to 43% fewer. Slow gained 0.7% for 15% to 20% more
// wrong-message chances, so Slow, and mode I (not tested), keep the old
// length. See the research note, section 13.
constexpr int kFrameReadSamples = 2812;
template <typename Mode>
inline constexpr int kReadSamples =
    (Mode::event_mode == 0 || Mode::event_mode == 1 || Mode::event_mode == 2)
        ? (kFrameReadSamples < Mode::ds_fft_out ? kFrameReadSamples : Mode::ds_fft_out)
        : Mode::payload_samples;

// Callsign hints (a priori decoding): limits on the hinted retry of a weak
// signal. Same Costas limit as ordered statistics decoding. Discrepancy limit
// set on 528 synthetic Normal-speed files of directed frames plus 96
// noise-only files, 16 heard stations (2026-11-18): all 158 right CRC-valid
// hint results scored at most 0.2, the one wrong result 0.246. At 0.12, 148
// of the 158 right results pass and no wrong one.
constexpr float kHintMaxDiscrepancy = 0.12f;
constexpr std::size_t kHintMaxHeard = 16;

// Hint time check (2026-11-29). A hint result (callsign hints, answered-
// station hints, list round) whose sender is a heard station with a known
// time (DecodeState::hint_heard_dt) must sit within kHintMaxTimeMove seconds
// of that time. Plain decodes are never checked. A JS8Call Plus 1.0.1 user
// saw "VA3OSO/P" at -60 dB and -3.47 s from the heard-station hint; the
// station's own frames were at +0.22 s. On 1,223 live periods, a station's
// time moved more than 1 s between frames in 37 of 19,356 cases (0.19%);
// at 0.5 s, 99 (0.51%), and 3 real hint frames were lost (moves of 0.50 to
// 0.57 s). The known wrong hint frames were 2.2 s to 3.7 s off.
// The hints also carry each station's "/P" flag (payload 64 from, 65 to),
// which they had left free. See the research note, section 20.
constexpr float kHintMaxTimeMove = 1.0f;

// Largest number of data symbols per block for noncoherent block detection
// (8^3 = 512 tone sequences). Blocks of 2 and 3 are read.
constexpr int kBlockSymbols = 3;

// Kahan-compensated accumulator. The Nuttall window is very sensitive to
// summation order; plain float accumulation shifts the coefficients enough to
// matter during correlation.
class Accumulator {
 public:
  explicit Accumulator(float initial = 0.0f)
      : value_(initial), correction_(0.0f) {}

  Accumulator& operator=(float value) {
    value_ = value;
    correction_ = 0.0f;
    return *this;
  }

  Accumulator& operator+=(float term) {
    float const adjusted = term - correction_;
    float const next = value_ + adjusted;
    correction_ = (next - value_) - adjusted;
    value_ = next;
    return *this;
  }

  operator float() const { return value_; }

 private:
  float value_;
  float correction_;
};

// One synchronization candidate: absolute frequency, time offset in seconds,
// and normalized correlation score.
struct Candidate {
  float frequency;
  float offset;
  float score;
};

// A successfully decoded frame, keyed by type and text so that duplicate
// detections can be merged.
struct Frame {
  int type;
  std::string text;

  bool operator==(Frame const&) const noexcept = default;

  struct Hash {
    std::size_t operator()(Frame const& frame) const noexcept {
      std::size_t const a = std::hash<int>{}(frame.type);
      std::size_t const b = std::hash<std::string>{}(frame.text);
      return a ^ (b + 0x9e3779b9u + (a << 6) + (a >> 2));
    }
  };

  using Map = std::unordered_map<Frame, int, Hash>;
};

// Per-submode decoder. All buffers are sized from the ModeProfile so that one
// template instantiation handles each JS8 speed level.
template <typename Mode>
class ChannelDecoder {
 public:
  ChannelDecoder() { initialize(); }

  std::size_t operator()(dec_data const& data, int position, int size,
                         EventEmitter emit);

 private:
  using Spectrum = std::array<std::complex<float>, Mode::fft_span / 2 + 1>;
  using Baseband = std::array<std::complex<float>, Mode::ds_fft_span / 2 + 1>;

  // --- Initialization -------------------------------------------------------

  void initialize();
  void build_window();
  void build_sync_waveforms();
  void build_subtraction_filter(int length,
                                std::array<std::complex<float>, Mode::nmax>& filter);

  // --- Signal conditioning --------------------------------------------------

  void prepare_baseband();
  void extract_channel(float frequency);
  // Power in bins kWideLow to kWideHigh (tones) for every channel symbol,
  // from a cut-out kWideExtraTones wider each side than extract_channel's,
  // with the same time and frequency fine-tuning. Index symbol * kWideBins +
  // bin - kWideLow.
  void extract_wide_energy(float frequency, float delta, int best_time,
                           std::vector<float>& energy) const;
  void compute_baseline(int first, int last);
  float evaluate_baseline(float x) const;

  // --- Synchronization and demodulation ------------------------------------

  std::vector<Candidate> find_candidates(int low_hz, int high_hz);
  float alignment_score(int offset, float frequency_delta);
  // Set for Deep's second attempt at a candidate (see kFitSmoothShare).
  bool smooth_fit_ = false;
  // Set for the local-noise retry (see kLocalNoiseMinSync).
  bool local_noise_ = false;
  // Set for the tone-noise retry (see kToneNoiseSpread); tone_noise_tried_
  // reports whether that attempt ran belief propagation.
  bool tone_noise_ = false;
  bool tone_noise_tried_ = false;
  // Set for the list round (see kListMaxShare); the listed frames' codeword
  // bits as +1 (a 1 bit) or -1, in reading order.
  bool list_only_ = false;
  std::vector<std::array<float, kCodeLength>> list_frames_;
  // Sync matches (of 21) of the last attempt's fit.
  int last_sync_matches_ = 0;
  // The first attempt's fit, so Deep's second attempt can skip a fit that
  // lands in the same place.
  int first_fit_time_ = 0;
  float first_fit_delta_ = 0.0f;
  // Frames reported so far in this period, with their position, for the
  // last-try position check (see kLastTryNearHz).
  struct Reported {
    float frequency;
    float offset;
    std::string text;
  };
  std::vector<Reported> reported_;
  // True when a frame with different text was reported within
  // kLastTryNearHz and kLastTryNearSeconds, and no frame with this text was.
  bool different_frame_near(float frequency, float offset, std::string const& text) const {
    bool near = false;
    for (auto const& frame : reported_) {
      if (std::abs(frequency - frame.frequency) > kLastTryNearHz ||
          std::abs(offset - frame.offset) > kLastTryNearSeconds) {
        continue;
      }
      if (frame.text == text) return false;
      near = true;
    }
    return near;
  }
  std::optional<Frame> attempt_decode(bool sync_stats, bool subtract,
                                      float& frequency, float& offset,
                                      int& hard_errors, float& snr,
                                      int& rescue_budget, EventEmitter emit);

  // --- Signal reconstruction -----------------------------------------------

  std::vector<std::complex<float>> make_reference(std::array<int, kChannelSymbols> const& tones,
                                                  float frequency);
  // Start of the reference in the audio to the nearest sample (seconds). The
  // fit finds the start on the downsampled grid only (5 ms at Normal and
  // Fast); subtracting a strong frame up to half a grid step off leaves part
  // of it behind over weaker frames. Searched around offset by the sum over
  // symbols of |audio x conj(reference)|^2.
  float refine_start(std::vector<std::complex<float>> const& reference, float offset) const;
  // Subtracts the reference, its strength and phase smoothed by filter; when
  // record is set, it receives the amount subtracted from each sample.
  void subtract_reference(std::vector<std::complex<float>> const& reference,
                          float offset,
                          std::array<std::complex<float>, Mode::nmax> const& filter,
                          std::vector<float>* record);

  // Frames subtracted in this period, for the neighbour re-subtraction (see
  // kResubtractTones): where, the tones, and the amount taken from each sample
  // from start on, and its level (dB, as reported).
  struct Subtracted {
    float frequency;
    float offset;
    std::array<int, kChannelSymbols> tones;
    std::size_t start;
    std::vector<float> amount;
    float snr = -99.0f;
  };
  std::vector<Subtracted> subtracted_;

  // --- Callsign hints -------------------------------------------------------

  void build_hints(dec_data const& data);

  // Payload bits each hint fixes: 0 or 1, or -1 where the hint says nothing.
  std::vector<std::array<std::int8_t, kPayloadBits>> hints_;
  // Heard stations (28-bit packed callsign) with a known expected time offset.
  std::vector<std::pair<std::uint32_t, float>> heard_times_;
  // Heard stroked callsigns (50-bit text) with a known expected time offset.
  std::vector<std::pair<std::uint64_t, float>> heard_text_times_;

  // Hint time check (see kHintMaxTimeMove): false when the payload is a
  // directed frame from a heard station, or a heartbeat, CQ or identity frame
  // from a heard stroked callsign, whose time is known, and the frame sits
  // more than kHintMaxTimeMove from it.
  bool sender_time_ok(std::array<std::int8_t, kPayloadBits> const& payload,
                      float offset) const {
    auto const off_time = [&](float dt) {
      return std::abs(offset - Mode::start_seconds - dt) > kHintMaxTimeMove;
    };
    if (payload[0] == 0 && payload[1] == 0) {
      std::uint64_t text = 0;
      for (std::size_t i = 0; i < 50; ++i) {
        text = (text << 1) | static_cast<std::uint64_t>(payload[3 + i]);
      }
      for (auto const& [heard, dt] : heard_text_times_) {
        if (heard == text) return !off_time(dt);
      }
      return true;
    }
    if (payload[0] != 0 || payload[1] != 1 || payload[2] != 1) return true;
    std::uint32_t from = 0;
    for (std::size_t i = 0; i < 28; ++i) {
      from = (from << 1) | static_cast<std::uint32_t>(payload[3 + i]);
    }
    for (auto const& [call, dt] : heard_times_) {
      if (call == from) return !off_time(dt);
    }
    return true;
  }

  // Deep decoding (DecodeParams::deep) for the current decode.
  bool deep_ = false;
  // Candidate score range find_candidates takes: [min_sync_, max_sync_).
  // The ordinary passes take kMinSync and up; the leftover pass narrows it
  // (see kLeftoverSyncShare).
  float min_sync_ = kMinSync;
  float max_sync_ = std::numeric_limits<float>::infinity();
  // True during the leftover pass: the last try is skipped there.
  bool leftover_pass_ = false;

  // --- Answered-station hint (see kHeartbeatSnrCommand) ----------------------

  // One hint per station answered by a heartbeat reply decoded this period.
  std::vector<std::array<std::int8_t, kPayloadBits>> answered_hints_;
  std::vector<std::uint32_t> answered_calls_;
  // True during the hint round: attempt_decode runs these hints and no pass.
  bool answered_only_ = false;
  // Sync matches (of 21) of the current candidate's last fit, 0 if none.
  int candidate_sync_matches_ = 0;
  // Payload of the last frame attempt_decode reported.
  std::array<std::int8_t, kPayloadBits> accepted_payload_{};

  // Adds a hint for the station the last reported frame answers, if that
  // frame is a directed frame with the HEARTBEAT SNR command.
  void learn_answered_station() {
    auto const& payload = accepted_payload_;
    if (payload[0] != 0 || payload[1] != 1 || payload[2] != 1) return;
    int command = 0;
    for (std::size_t bit = 59; bit < 64; ++bit) command = (command << 1) | payload[bit];
    if (command != kHeartbeatSnrCommand) return;
    std::uint32_t to = 0;
    for (std::size_t i = 0; i < 28; ++i) {
      to = (to << 1) | static_cast<std::uint32_t>(payload[31 + i]);
    }
    if (to == 0) return;
    if (std::find(answered_calls_.begin(), answered_calls_.end(), to) != answered_calls_.end()) {
      return;
    }
    answered_calls_.push_back(to);

    // Frame type 3 (directed), the answered station as the "to" callsign,
    // the command, both portable flags clear, data flag clear, last-frame and
    // first-frame flags set. The sender and the SNR number stay free.
    std::array<std::int8_t, kPayloadBits> hint;
    hint.fill(-1);
    hint[0] = 0;
    hint[1] = 1;
    hint[2] = 1;
    for (std::size_t i = 0; i < 28; ++i) hint[31 + i] = payload[31 + i];
    for (std::size_t bit = 59; bit < 64; ++bit) hint[bit] = payload[bit];
    hint[64] = 0;
    hint[65] = 0;
    hint[72] = 0;
    hint[73] = 1;
    hint[74] = 1;
    answered_hints_.push_back(hint);
  }

  // --- Buffers --------------------------------------------------------------

  std::array<float, Mode::fft_span> window_{};
  std::array<std::array<std::array<std::complex<float>, Mode::downsample_sps>, 7>, 3>
      sync_waveforms_{};
  alignas(64) std::array<std::complex<float>, Mode::downsample_sps> symbol_fft_{};
  alignas(64) std::array<std::complex<float>, Mode::nmax> subtract_filter_{};
  // kFilterLength window, for the neighbour re-subtraction.
  alignas(64) std::array<std::complex<float>, Mode::nmax> short_filter_{};
  alignas(64) std::array<std::complex<float>, Mode::nmax> subtract_work_{};
  alignas(64) std::array<std::complex<float>, Mode::ds_fft_span / 2 + 1> baseband_spectrum_{};
  alignas(64) std::array<std::complex<float>, Mode::fft_span / 2 + 1> spectrum_{};
  alignas(64) std::array<std::complex<float>, kComplexCapacity> channel_{};
  std::array<float, Mode::nmax> samples_{};
  std::vector<float> baseband_input_;

  std::array<std::array<float, Mode::spectra>, Mode::nsps> spectra_{};
  std::array<float, Mode::nsps> average_spectrum_{};
  std::array<float, Mode::fft_span> windowed_{};

  // Baseline fit.
  using Points = Eigen::Matrix<double, 6, 2>;
  using Vandermonde = Eigen::Matrix<double, 6, 6>;
  using Coefficients = Eigen::Vector<double, 6>;

  Points points_{};
  Vandermonde vandermonde_{};
  Coefficients coefficients_{};

  inline static const auto& kCostas = protocol::costas(Mode::costas_type);

  inline static const auto kTaper = [] {
    std::array<std::array<float, Mode::taper_span + 1>, 2> taper{};
    constexpr float pi = js8core::compat::numbers::pi_v<float>;
    for (int i = 0; i <= Mode::taper_span; ++i) {
      float const c = std::cos(i * pi / Mode::taper_span);
      taper[0][static_cast<std::size_t>(i)] = 0.5f * (1.0f - c);  // head
      taper[1][static_cast<std::size_t>(i)] = 0.5f * (1.0f + c);  // tail
    }
    return taper;
  }();

  inline static const auto kBaselineNodes = [] {
    std::array<double, 6> nodes{};
    constexpr double slice = js8core::compat::numbers::pi / (2.0 * 6);
    for (std::size_t i = 0; i < nodes.size(); ++i) {
      nodes[i] = 0.5 * (1.0 - std::cos(slice * (2.0 * i + 1.0)));
    }
    return nodes;
  }();
};

// ---------------------------------------------------------------------------
// Initialization
// ---------------------------------------------------------------------------

template <typename Mode>
void ChannelDecoder<Mode>::initialize() {
  baseband_input_.assign(Mode::ds_fft_span, 0.0f);
  build_window();
  build_sync_waveforms();
  build_subtraction_filter(Mode::filter_length, subtract_filter_);
  build_subtraction_filter(kFilterLength, short_filter_);
}

template <typename Mode>
void ChannelDecoder<Mode>::build_window() {
  constexpr float a0 = 0.3635819f;
  constexpr float a1 = -0.4891775f;
  constexpr float a2 = 0.1365995f;
  constexpr float a3 = -0.0106411f;
  float const pi = 4.0f * std::atan(1.0f);

  float total = 0.0f;
  for (std::size_t i = 0; i < window_.size(); ++i) {
    Accumulator value(a0);
    value += a1 * std::cos(2.0f * pi * i / window_.size());
    value += a2 * std::cos(4.0f * pi * i / window_.size());
    value += a3 * std::cos(6.0f * pi * i / window_.size());
    window_[i] = value;
    total += value;
  }

  float const scale = static_cast<float>(window_.size()) / (300.0f * total);
  for (float& value : window_) value *= scale;
}

template <typename Mode>
void ChannelDecoder<Mode>::build_sync_waveforms() {
  for (int block = 0; block < 3; ++block) {
    for (int column = 0; column < 7; ++column) {
      float const step =
          kTau * static_cast<float>(kCostas[block][column]) / Mode::downsample_sps;
      float phase = 0.0f;
      for (int i = 0; i < Mode::downsample_sps; ++i) {
        sync_waveforms_[static_cast<std::size_t>(block)]
                       [static_cast<std::size_t>(column)]
                       [static_cast<std::size_t>(i)] = std::polar(1.0f, phase);
        phase = std::fmod(phase + step, kTau);
      }
    }
  }
}

template <typename Mode>
void ChannelDecoder<Mode>::build_subtraction_filter(
    int length, std::array<std::complex<float>, Mode::nmax>& filter) {
  int const radius = length / 2;
  const float pi = 4.0f * std::atan(1.0f);

  // A periodic FFT filter is indexed by signed time delay modulo N. Lags
  // below zero belong at the *end* of the N-point array, not after the
  // positive taps. Otherwise the filter has a spurious ~700-sample delay,
  // which ruins phase-aware subtraction of overlapping signals.
  filter.fill(kZero);
  float tap_sum = 0.0f;
  for (int lag = -radius; lag <= radius; ++lag) {
    const float amplitude = std::cos(pi * lag / static_cast<float>(length));
    const float weight = amplitude * amplitude;
    tap_sum += weight;
    const auto sample = static_cast<std::size_t>(
        lag < 0 ? Mode::nmax + lag : lag);
    filter[sample] = {weight, 0.0f};
  }
  for (auto& tap : filter) {
    tap *= (1.0f / tap_sum);
  }

  // Pair a pre-normalized frequency response with an unscaled inverse FFT.
  pocketfft::c2c<float>(shape_t{static_cast<std::size_t>(Mode::nmax)},
                        stride_t{kComplexStride}, stride_t{kComplexStride},
                        shape_t{0}, true, filter.data(),
                        filter.data(), 1.0f / Mode::nmax, 1);
}

// ---------------------------------------------------------------------------
// Signal conditioning
// ---------------------------------------------------------------------------

template <typename Mode>
void ChannelDecoder<Mode>::prepare_baseband() {
  std::fill(baseband_input_.begin(), baseband_input_.end(), 0.0f);
  std::copy(samples_.begin(), samples_.end(), baseband_input_.begin());

  pocketfft::r2c<float>(shape_t{static_cast<std::size_t>(Mode::ds_fft_span)},
                        stride_t{kFloatStride}, stride_t{kComplexStride},
                        shape_t{0}, true, baseband_input_.data(),
                        baseband_spectrum_.data(), 1.0f, 1);
}

template <typename Mode>
void ChannelDecoder<Mode>::extract_channel(float frequency) {
  constexpr float resolution = 12000.0f / Mode::ds_fft_span;
  constexpr float baud = 12000.0f / Mode::nsps;

  float const top_hz = frequency + 8.5f * baud;
  float const bottom_hz = frequency - 1.5f * baud;
  int const center = static_cast<int>(std::round(frequency / resolution));
  int const top = std::min(static_cast<int>(std::round(top_hz / resolution)),
                           Mode::ds_fft_span / 2);
  int const bottom = std::max(0, static_cast<int>(std::round(bottom_hz / resolution)));

  std::size_t const taper_count = Mode::taper_span + 1;
  std::size_t const width = static_cast<std::size_t>(top - bottom + 1);

  std::fill_n(channel_.begin(), Mode::ds_fft_out, kZero);
  std::copy(baseband_spectrum_.begin() + bottom,
            baseband_spectrum_.begin() + bottom + static_cast<std::ptrdiff_t>(width),
            channel_.begin());

  auto head = channel_.begin();
  auto tail = channel_.begin() + static_cast<std::ptrdiff_t>(width);

  for (std::size_t i = 0; i < taper_count; ++i) {
    head[i] *= kTaper[0][i];
    tail[-static_cast<std::ptrdiff_t>(taper_count) + static_cast<std::ptrdiff_t>(i)] *=
        kTaper[1][i];
  }

  int const rotation = center - bottom;
  std::rotate(channel_.begin(), channel_.begin() + rotation,
              channel_.begin() + Mode::ds_fft_out);

  // The inverse DFT must be *unscaled*, matching FFTW_BACKWARD in the
  // desktop reference. The sample-amplitude normalization immediately below
  // already accounts for the input/output FFT lengths. Applying pocketfft's
  // optional 1/N factor here as well attenuates the channel twice, collapsing
  // every decoded SNR to its -60 dB reporting floor.
  pocketfft::c2c<float>(shape_t{static_cast<std::size_t>(Mode::ds_fft_out)},
                        stride_t{kComplexStride}, stride_t{kComplexStride},
                        shape_t{0}, false, channel_.data(), channel_.data(),
                        1.0f, 1);

  float const scale =
      1.0f / std::sqrt(static_cast<float>(Mode::ds_fft_span) * Mode::ds_fft_out);
  for (int i = 0; i < Mode::ds_fft_out; ++i) {
    channel_[static_cast<std::size_t>(i)] *= scale;
  }
}

template <typename Mode>
float ChannelDecoder<Mode>::evaluate_baseline(float x) const {
  double value = 0.0;
  double power = 1.0;
  for (int i = 0; i < 3; ++i) {
    value += (coefficients_(2 * i) + coefficients_(2 * i + 1) * x) * power;
    power *= x * x;
  }
  return static_cast<float>(value);
}

template <typename Mode>
void ChannelDecoder<Mode>::compute_baseline(int first, int last) {
  constexpr std::size_t bottom =
      static_cast<std::size_t>(kBaselineMinHz / Mode::bin_hz + 0.5f);
  constexpr std::size_t top =
      static_cast<std::size_t>(kBaselineMaxHz / Mode::bin_hz + 0.5f);
  constexpr std::size_t span = top - bottom + 1;
  constexpr std::size_t arm = span / (2 * kBaselineNodes.size());

  auto data = average_spectrum_.begin() + static_cast<std::ptrdiff_t>(bottom);
  auto end = data + static_cast<std::ptrdiff_t>(span);

  std::transform(data, end, data, [](float value) {
    return 10.0f * std::log10(std::max(value, 1.0e-30f));
  });

  for (std::size_t i = 0; i < kBaselineNodes.size(); ++i) {
    double const node = static_cast<double>(span) * kBaselineNodes[i];
    auto base = data + static_cast<std::ptrdiff_t>(std::round(node));
    auto from = std::clamp(base - static_cast<std::ptrdiff_t>(arm), data, end);
    auto to = std::clamp(base + static_cast<std::ptrdiff_t>(arm), data, end);
    std::vector<float> window(from, to);
    std::size_t const pick = window.size() * kBaselineSamplePercent / 100;
    std::nth_element(window.begin(),
                     window.begin() + static_cast<std::ptrdiff_t>(pick),
                     window.end());
    points_.row(static_cast<Eigen::Index>(i)) << node,
        window[static_cast<std::size_t>(pick)];
  }

  Eigen::VectorXd x = points_.col(0);
  Eigen::VectorXd y = points_.col(1);

  vandermonde_.col(0).setOnes();
  for (Eigen::Index i = 1; i < vandermonde_.cols(); ++i) {
    vandermonde_.col(i) = vandermonde_.col(i - 1).cwiseProduct(x);
  }
  coefficients_ = vandermonde_.colPivHouseholderQr().solve(y);

  float const last_index = static_cast<float>(span - 1);
  average_spectrum_.fill(0.0f);
  for (int i = first; i <= last; ++i) {
    float const mapped = (i - first) * last_index / static_cast<float>(last - first);
    average_spectrum_[static_cast<std::size_t>(i)] =
        evaluate_baseline(mapped) + 0.65f;
  }
}

// ---------------------------------------------------------------------------
// Synchronization and demodulation
// ---------------------------------------------------------------------------

template <typename Mode>
float ChannelDecoder<Mode>::alignment_score(int offset, float frequency_delta) {
  constexpr float down_rate = 12000.0f / Mode::downsample_factor;
  constexpr float phase_step = kTau / down_rate;

  std::array<std::complex<float>, Mode::downsample_sps> rotation;
  if (frequency_delta != 0.0f) {
    float const step = phase_step * frequency_delta;
    float phase = 0.0f;
    for (int i = 0; i < Mode::downsample_sps; ++i) {
      rotation[static_cast<std::size_t>(i)] = std::polar(1.0f, phase);
      phase = std::fmod(phase + step, kTau);
      if (phase < 0.0f) phase += kTau;
    }
  } else {
    rotation.fill(std::complex<float>{1.0f, 0.0f});
  }

  float score = 0.0f;
  for (int block = 0; block < 3; ++block) {
    for (int column = 0; column < 7; ++column) {
      int const start =
          36 * block * Mode::downsample_sps + offset + column * Mode::downsample_sps;
      if (start < 0 || start + Mode::downsample_sps > kReadSamples<Mode>) {
        continue;
      }

      std::complex<float> sum{0.0f, 0.0f};
      for (int i = 0; i < Mode::downsample_sps; ++i) {
        auto const& wave =
            sync_waveforms_[static_cast<std::size_t>(block)]
                           [static_cast<std::size_t>(column)]
                           [static_cast<std::size_t>(i)];
        sum += channel_[static_cast<std::size_t>(start + i)] *
               std::conj(rotation[static_cast<std::size_t>(i)] * wave);
      }
      score += std::norm(sum);
    }
  }
  return score;
}

template <typename Mode>
std::vector<Candidate> ChannelDecoder<Mode>::find_candidates(int low_hz,
                                                             int high_hz) {
  // Invalid or inverted bands must not reach the polynomial baseline fit or
  // be turned into negative/huge vector allocation sizes.
  if (low_hz >= high_hz || high_hz <= 0 || low_hz > 4910) return {};
  average_spectrum_.fill(0.0f);

  for (int j = 0; j < Mode::spectra; ++j) {
    int const start = j * Mode::time_step;
    int const stop = start + Mode::fft_span;
    if (stop > Mode::nmax) break;

    for (int i = 0; i < Mode::fft_span; ++i) {
      windowed_[static_cast<std::size_t>(i)] =
          samples_[static_cast<std::size_t>(start + i)] * window_[static_cast<std::size_t>(i)];
    }

    pocketfft::r2c<float>(shape_t{static_cast<std::size_t>(Mode::fft_span)},
                          stride_t{kFloatStride}, stride_t{kComplexStride},
                          shape_t{0}, true, windowed_.data(), spectrum_.data(),
                          1.0f, 1);

    for (int i = 0; i < Mode::nsps; ++i) {
      float const power = std::norm(spectrum_[static_cast<std::size_t>(i)]);
      spectra_[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] = power;
      average_spectrum_[static_cast<std::size_t>(i)] += power;
    }
  }

  int const requested_width = high_hz - low_hz;
  if (low_hz < 100) {
    low_hz = 100;
    if (requested_width < 100) high_hz = low_hz + requested_width;
  }
  if (high_hz > 4910) {
    high_hz = 4910;
    if (requested_width < 100) low_hz = high_hz - requested_width;
  }

  int const first = std::max(0, static_cast<int>(std::round(low_hz / Mode::bin_hz)));
  int const last = static_cast<int>(std::round(high_hz / Mode::bin_hz));
  // Even a positive-width Hz interval can collapse to a single FFT bin
  // after rounding. The baseline fit divides by (last - first).
  if (first >= last || last + kOversample * (kToneRows - 1) >= Mode::nsps)
    return {};

  compute_baseline(first, last);

  std::vector<Candidate> entries;
  entries.reserve(static_cast<std::size_t>(last - first + 1));
  // Each bin's second start time (see kSecondStartMinSteps), and the score of
  // every start time tried in the current bin.
  std::vector<Candidate> seconds;
  seconds.reserve(static_cast<std::size_t>(last - first + 1));
  std::vector<float> delta_scores(static_cast<std::size_t>(2 * Mode::search_radius + 1));

  for (int bin = first; bin <= last; ++bin) {
    float best = -std::numeric_limits<float>::infinity();
    int best_offset = -Mode::search_radius;

    for (int delta = -Mode::search_radius; delta <= Mode::search_radius; ++delta) {
      std::array<std::array<float, 3>, 2> sums{};

      for (int block = 0; block < 3; ++block) {
        for (int column = 0; column < 7; ++column) {
          int const time = delta + Mode::start_step + kStepsPerSymbol * column +
                           block * 36 * kStepsPerSymbol;
          if (time < 0 || time >= Mode::spectra) continue;

          sums[0][static_cast<std::size_t>(block)] +=
              spectra_[static_cast<std::size_t>(bin + kOversample * kCostas[block][column])]
                      [static_cast<std::size_t>(time)];

          for (int tone = 0; tone < 7; ++tone) {
            sums[1][static_cast<std::size_t>(block)] +=
                spectra_[static_cast<std::size_t>(bin + kOversample * tone)]
                        [static_cast<std::size_t>(time)];
          }
        }
      }

      auto const ratio = [&sums](int from, int to) {
        float signal = 0.0f;
        float total = 0.0f;
        for (int i = from; i <= to; ++i) {
          signal += sums[0][static_cast<std::size_t>(i)];
          total += sums[1][static_cast<std::size_t>(i)];
        }
        return signal / ((total - signal) / 6.0f);
      };

      float const score = std::max({ratio(0, 2), ratio(0, 1), ratio(1, 2)});
      delta_scores[static_cast<std::size_t>(delta + Mode::search_radius)] =
          std::isfinite(score) ? score : -std::numeric_limits<float>::infinity();
      if (std::isfinite(score) && score > best) {
        best = score;
        best_offset = delta;
      }
    }

    // The spectra fill the whole 2-symbol FFT span with audio under a window
    // that peaks one symbol in, so a tone scores best when the spectrum
    // starts 2 steps (half a symbol) before it. Counting from the true step
    // (start_step plus those 2) keeps the candidate time on the signal's
    // start instead of 1.5 steps early.
    entries.push_back(Candidate{
        Mode::bin_hz * bin,
        (best_offset + Mode::start_step + 2) * Mode::step_seconds - Mode::start_seconds,
        best});

    // The bin's best local peak at least kSecondStartMinSteps from best_offset.
    float second = -std::numeric_limits<float>::infinity();
    int second_offset = 0;
    int const tried = 2 * Mode::search_radius + 1;
    for (int i = 0; i < tried; ++i) {
      int const delta = i - Mode::search_radius;
      if (std::abs(delta - best_offset) < kSecondStartMinSteps) continue;
      float const value = delta_scores[static_cast<std::size_t>(i)];
      if (i > 0 && delta_scores[static_cast<std::size_t>(i - 1)] > value) continue;
      if (i + 1 < tried && delta_scores[static_cast<std::size_t>(i + 1)] > value) continue;
      if (value > second) {
        second = value;
        second_offset = delta;
      }
    }
    if (std::isfinite(second)) {
      seconds.push_back(Candidate{
          Mode::bin_hz * bin,
          (second_offset + Mode::start_step + 2) * Mode::step_seconds - Mode::start_seconds,
          second});
    }
  }

  if (entries.empty()) return {};

  std::vector<float> scores;
  scores.reserve(entries.size());
  for (auto const& entry : entries) scores.push_back(entry.score);

  std::size_t const rank = scores.size() * 4 / 10;
  std::nth_element(scores.begin(), scores.begin() + static_cast<std::ptrdiff_t>(rank),
                   scores.end());
  float const reference = scores[rank];
  if (!std::isfinite(reference) || reference <= 1.0e-12f) return {};

  for (auto& entry : entries) entry.score /= reference;
  for (auto& entry : seconds) entry.score /= reference;

  std::vector<std::size_t> order(entries.size());
  std::iota(order.begin(), order.end(), 0);
  std::stable_sort(order.begin(), order.end(), [&entries](std::size_t a, std::size_t b) {
    return entries[a].score > entries[b].score;
  });

  std::vector<char> removed(entries.size(), 0);
  std::vector<Candidate> selected;

  for (std::size_t index : order) {
    if (removed[index]) continue;

    Candidate const& candidate = entries[index];
    if (!std::isfinite(candidate.score) || candidate.score < min_sync_) break;

    // A candidate scoring max_sync_ or more is not taken (the leftover pass),
    // but still clears its neighbours, as it would in an ordinary pass.
    if (candidate.score < max_sync_) selected.push_back(candidate);
    if (selected.size() >= kMaxCandidates) break;

    // A neighbour is cleared only when its best start time is within one
    // symbol of this candidate's. A neighbour whose best start is elsewhere
    // is another frame, or a frame this candidate's wrong-time score would
    // otherwise hide.
    float const same_start = kSecondStartMinSteps * Mode::step_seconds;
    for (std::size_t other = 0; other < entries.size(); ++other) {
      if (!removed[other] &&
          std::abs(entries[other].frequency - candidate.frequency) <= Mode::az &&
          std::abs(entries[other].offset - candidate.offset) < same_start) {
        removed[other] = 1;
      }
    }
  }

  // Second start times, best first, after the ordinary candidates.
  if (!seconds.empty() && selected.size() < kMaxCandidates) {
    float const min_apart = kSecondStartMinSteps * Mode::step_seconds;
    std::stable_sort(seconds.begin(), seconds.end(),
                     [](Candidate const& a, Candidate const& b) { return a.score > b.score; });
    std::vector<char> gone(seconds.size(), 0);
    std::size_t const ordinary = selected.size();
    for (std::size_t i = 0; i < seconds.size(); ++i) {
      if (gone[i]) continue;
      Candidate const& candidate = seconds[i];
      if (!std::isfinite(candidate.score) || candidate.score < min_sync_) break;
      for (std::size_t j = i + 1; j < seconds.size(); ++j) {
        if (std::abs(seconds[j].frequency - candidate.frequency) <= Mode::az) gone[j] = 1;
      }
      if (candidate.score >= max_sync_) continue;
      bool same_start = false;
      for (std::size_t k = 0; k < ordinary; ++k) {
        if (std::abs(selected[k].frequency - candidate.frequency) <= Mode::az &&
            std::abs(selected[k].offset - candidate.offset) < min_apart) {
          same_start = true;
          break;
        }
      }
      if (same_start) continue;
      selected.push_back(candidate);
      if (selected.size() >= kMaxCandidates) break;
    }
  }

  return selected;
}

template <typename Mode>
void ChannelDecoder<Mode>::extract_wide_energy(float frequency, float delta,
                                               int best_time,
                                               std::vector<float>& energy) const {
  constexpr float resolution = 12000.0f / Mode::ds_fft_span;
  constexpr float baud = 12000.0f / Mode::nsps;
  constexpr float down_rate = 12000.0f / Mode::downsample_factor;

  // Cut-out and tapers as in extract_channel, wider on both sides.
  int const center = static_cast<int>(std::round(frequency / resolution));
  int const top = std::min(
      static_cast<int>(std::round((frequency + (8.5f + kWideExtraTones<Mode>) * baud) / resolution)),
      Mode::ds_fft_span / 2);
  int const bottom = std::max(
      0, static_cast<int>(std::round((frequency - (1.5f + kWideExtraTones<Mode>) * baud) / resolution)));
  std::size_t const taper_count = Mode::taper_span + 1;
  std::size_t const width = static_cast<std::size_t>(top - bottom + 1);

  std::vector<std::complex<float>> wide(static_cast<std::size_t>(Mode::ds_fft_out), kZero);
  std::copy(baseband_spectrum_.begin() + bottom,
            baseband_spectrum_.begin() + bottom + static_cast<std::ptrdiff_t>(width),
            wide.begin());
  for (std::size_t i = 0; i < taper_count; ++i) {
    wide[i] *= kTaper[0][i];
    wide[width - taper_count + i] *= kTaper[1][i];
  }
  std::rotate(wide.begin(), wide.begin() + (center - bottom),
              wide.begin() + Mode::ds_fft_out);
  pocketfft::c2c<float>(shape_t{static_cast<std::size_t>(Mode::ds_fft_out)},
                        stride_t{kComplexStride}, stride_t{kComplexStride},
                        shape_t{0}, false, wide.data(), wide.data(), 1.0f, 1);

  // Same scale as extract_channel, then the same frequency correction as
  // attempt_decode applies to channel_.
  float const scale =
      1.0f / std::sqrt(static_cast<float>(Mode::ds_fft_span) * Mode::ds_fft_out);
  std::complex<float> const rotation_step = std::polar(1.0f, -delta * (kTau / down_rate));
  std::complex<float> rotation{1.0f, 0.0f};
  for (int i = 0; i < Mode::ds_fft_out; ++i) {
    wide[static_cast<std::size_t>(i)] *= scale;
    if (i < kReadSamples<Mode>) {
      rotation *= rotation_step;
      wide[static_cast<std::size_t>(i)] *= rotation;
    }
  }

  energy.assign(static_cast<std::size_t>(kChannelSymbols * kWideBins<Mode>), 0.0f);
  std::vector<std::complex<float>> symbol(static_cast<std::size_t>(Mode::downsample_sps));
  for (int index = 0; index < kChannelSymbols; ++index) {
    int const start = best_time + index * Mode::downsample_sps;
    std::fill(symbol.begin(), symbol.end(), kZero);
    if (start >= 0 && start + Mode::downsample_sps <= kReadSamples<Mode>) {
      std::copy(wide.begin() + start, wide.begin() + start + Mode::downsample_sps,
                symbol.begin());
    }
    pocketfft::c2c<float>(shape_t{static_cast<std::size_t>(Mode::downsample_sps)},
                          stride_t{kComplexStride}, stride_t{kComplexStride},
                          shape_t{0}, true, symbol.data(), symbol.data(), 1.0f, 1);
    for (int bin = kWideLow<Mode>; bin <= kWideHigh<Mode>; ++bin) {
      energy[static_cast<std::size_t>(index * kWideBins<Mode> + bin - kWideLow<Mode>)] = std::norm(
          symbol[static_cast<std::size_t>((bin + Mode::downsample_sps) % Mode::downsample_sps)] /
          1000.0f);
    }
  }
}

template <typename Mode>
std::optional<Frame> ChannelDecoder<Mode>::attempt_decode(
    bool sync_stats, bool subtract, float& frequency, float& offset,
    int& hard_errors, float& snr, int& rescue_budget, EventEmitter emit) {
  constexpr float frequency_resolution = 12000.0f / Mode::fft_span;
  constexpr float down_rate = 12000.0f / Mode::downsample_factor;
  constexpr float down_period = 1.0f / down_rate;

  int const bin = static_cast<int>(std::round(frequency / frequency_resolution));
  float const linear_base =
      std::pow(10.0f, 0.1f * (average_spectrum_[static_cast<std::size_t>(bin)] -
                              Mode::baseline_offset));

  extract_channel(frequency);

  int const start_origin =
      static_cast<int>(std::round((offset + Mode::start_seconds) * down_rate));
  int origin = start_origin;
  float best_score = 0.0f;
  int best_time = 0;
  float refined_offset = 0.0f;
  float best_delta = 0.0f;
  constexpr float tone_hz = 12000.0f / Mode::nsps;

  // Sync score for the fit, optionally smoothed across frequency (see
  // kFitSmoothShare).
  auto fit_score = [&](int at, float delta, bool smooth) -> float {
    if (!smooth) return alignment_score(at, delta);
    double total = 0.0;
    for (int k = -kFitSmoothReach; k <= kFitSmoothReach; ++k) {
      total += kFitSmoothWeights[static_cast<std::size_t>(k + kFitSmoothReach)] *
               alignment_score(at, delta + k * tone_hz);
    }
    return static_cast<float>(total);
  };

  // Time, then frequency, then time again at the corrected frequency over
  // half the first window (as WSJT-X does in ft8b).
  auto fit = [&](bool smooth) {
    origin = start_origin;
    best_score = 0.0f;
    best_time = 0;
    for (int candidate = origin - Mode::quarter_symbol;
         candidate <= origin + Mode::quarter_symbol; ++candidate) {
      float const score = fit_score(candidate, 0.0f, smooth);
      if (score > best_score) {
        best_score = score;
        best_time = candidate;
      }
    }

    refined_offset = best_time * down_period;
    origin = static_cast<int>(std::round(refined_offset * down_rate));
    best_score = 0.0f;
    best_delta = 0.0f;

    for (int step = -kFreqSearchSteps; step <= kFreqSearchSteps; ++step) {
      float const delta = step * 0.5f;
      float const score = fit_score(origin, delta, smooth);
      if (score > best_score) {
        best_score = score;
        best_delta = delta;
      }
    }

    float best_retime = 0.0f;
    int retime = origin;
    for (int candidate = origin - Mode::quarter_symbol / 2;
         candidate <= origin + Mode::quarter_symbol / 2; ++candidate) {
      float const score = fit_score(candidate, best_delta, smooth);
      if (score > best_retime) {
        best_retime = score;
        retime = candidate;
      }
    }
    best_time = retime;
    refined_offset = best_time * down_period;
    origin = static_cast<int>(std::round(refined_offset * down_rate));
  };

  constexpr bool smooth_speed = Mode::nsps >= kWideMinSymbolSamples;
  fit(smooth_speed && smooth_fit_);
  if (smooth_speed && !deep_ && !smooth_fit_) {
    float const centre = alignment_score(origin, best_delta);
    float const side = 0.5f * (alignment_score(origin, best_delta + tone_hz) +
                               alignment_score(origin, best_delta - tone_hz));
    double const share = centre > 0.0f ? side / centre : 0.0;
    if (share >= kFitSmoothShare) fit(true);
  }
  // Deep's second attempt: a smoothed fit that lands on the first attempt's
  // time and frequency would repeat that failed attempt exactly, so stop.
  if (smooth_fit_) {
    if (best_time == first_fit_time_ && best_delta == first_fit_delta_) return std::nullopt;
  } else {
    first_fit_time_ = best_time;
    first_fit_delta_ = best_delta;
  }

  float const phase_step = -best_delta * (kTau / down_rate);
  std::complex<float> const rotation_step = std::polar(1.0f, phase_step);
  std::complex<float> rotation{1.0f, 0.0f};
  for (int i = 0; i < kReadSamples<Mode>; ++i) {
    rotation *= rotation_step;
    channel_[static_cast<std::size_t>(i)] *= rotation;
  }

  offset = refined_offset;
  frequency += best_delta;
  float const sync = alignment_score(origin, 0.0f);

  std::array<std::array<float, kChannelSymbols>, kToneRows> tone_power{};
  std::array<std::array<std::complex<float>, kChannelSymbols>, kToneRows> tone_value{};
  // Power just below tone 0 and just above tone 7, for the spread reading.
  std::array<std::array<float, kChannelSymbols>, 2> edge_power{};

  for (int symbol = 0; symbol < kChannelSymbols; ++symbol) {
    int const start = best_time + symbol * Mode::downsample_sps;
    symbol_fft_.fill(kZero);
    if (start >= 0 && start + Mode::downsample_sps <= kReadSamples<Mode>) {
      std::copy(channel_.begin() + start,
                channel_.begin() + start + Mode::downsample_sps,
                symbol_fft_.begin());
    }

    pocketfft::c2c<float>(shape_t{static_cast<std::size_t>(Mode::downsample_sps)},
                          stride_t{kComplexStride}, stride_t{kComplexStride},
                          shape_t{0}, true, symbol_fft_.data(),
                          symbol_fft_.data(), 1.0f, 1);

    for (int row = 0; row < kToneRows; ++row) {
      tone_power[static_cast<std::size_t>(row)][static_cast<std::size_t>(symbol)] =
          std::abs(symbol_fft_[static_cast<std::size_t>(row)]) / 1000.0f;
      tone_value[static_cast<std::size_t>(row)][static_cast<std::size_t>(symbol)] =
          symbol_fft_[static_cast<std::size_t>(row)] / 1000.0f;
    }
    edge_power[0][static_cast<std::size_t>(symbol)] =
        std::norm(symbol_fft_[Mode::downsample_sps - 1] / 1000.0f);
    edge_power[1][static_cast<std::size_t>(symbol)] =
        std::norm(symbol_fft_[kToneRows] / 1000.0f);
  }

  int sync_matches = 0;
  for (std::size_t block = 0; block < kCostas.size(); ++block) {
    std::size_t const base = block * 36;
    for (std::size_t column = 0; column < 7; ++column) {
      std::size_t const position = base + column;
      int best_row = 0;
      for (int row = 1; row < kToneRows; ++row) {
        if (tone_power[static_cast<std::size_t>(row)][position] >
            tone_power[static_cast<std::size_t>(best_row)][position]) {
          best_row = row;
        }
      }
      if (kCostas[block][column] == best_row) ++sync_matches;
    }
  }

  last_sync_matches_ = sync_matches;
  candidate_sync_matches_ = sync_matches;

  // 6 or fewer: dropped, except at Normal and Slow speeds, where the spread
  // reading decides just before the decode passes (see kWeakSyncMinSpread).
  bool const weak_sync = sync_matches <= 6;
  if (weak_sync && !smooth_speed) return std::nullopt;

  if (sync_stats && !weak_sync) {
    events::SyncState event;
    event.kind = events::SyncState::Kind::Candidate;
    event.mode = Mode::event_mode;
    event.frequency = frequency;
    event.dt = offset;
    event.sync.candidate = sync_matches;
    emit(event);
  }

  std::array<std::array<float, kDataSymbols>, kToneRows> data_power{};
  for (int row = 0; row < kToneRows; ++row) {
    std::copy(tone_power[static_cast<std::size_t>(row)].begin() + 7,
              tone_power[static_cast<std::size_t>(row)].begin() + 36,
              data_power[static_cast<std::size_t>(row)].begin());
    std::copy(tone_power[static_cast<std::size_t>(row)].begin() + 43,
              tone_power[static_cast<std::size_t>(row)].begin() + 72,
              data_power[static_cast<std::size_t>(row)].begin() + 29);
  }

  std::array<float, 3 * kDataSymbols> amplitude_llr{};
  std::array<float, 3 * kDataSymbols> logarithmic_llr{};

  for (int symbol = 0; symbol < kDataSymbols; ++symbol) {
    std::array<float, kToneRows> power{};
    for (int row = 0; row < kToneRows; ++row) {
      power[static_cast<std::size_t>(row)] =
          data_power[static_cast<std::size_t>(row)][static_cast<std::size_t>(symbol)];
    }

    std::size_t const bit0 = static_cast<std::size_t>(3 * symbol);
    std::size_t const bit1 = bit0 + 1;
    std::size_t const bit2 = bit0 + 2;

    amplitude_llr[bit0] = std::max({power[4], power[5], power[6], power[7]}) -
                          std::max({power[0], power[1], power[2], power[3]});
    amplitude_llr[bit1] = std::max({power[2], power[3], power[6], power[7]}) -
                          std::max({power[0], power[1], power[4], power[5]});
    amplitude_llr[bit2] = std::max({power[1], power[3], power[5], power[7]}) -
                          std::max({power[0], power[2], power[4], power[6]});

    for (float& value : power) value = std::log(value + 1e-32f);

    logarithmic_llr[bit0] = std::max({power[4], power[5], power[6], power[7]}) -
                            std::max({power[0], power[1], power[2], power[3]});
    logarithmic_llr[bit1] = std::max({power[2], power[3], power[6], power[7]}) -
                            std::max({power[0], power[1], power[4], power[5]});
    logarithmic_llr[bit2] = std::max({power[1], power[3], power[5], power[7]}) -
                            std::max({power[0], power[2], power[4], power[6]});
  }

  // Readings are scaled to unit spread, then multiplied by this factor.
  // Deep uses 6.0: measured 2026-11-19, it decodes a few more messages on
  // fading and crowded sets, loses none and adds no wrong messages, but a
  // crowded band takes about 1.4 times as long, so Normal keeps 2.83.
  float const scale = deep_ ? 6.0f : 2.83f;
  auto normalize = [scale](auto& values) {
    float sum = 0.0f;
    float squares = 0.0f;
    for (float value : values) {
      sum += value;
      squares += value * value;
    }
    float const mean = sum / values.size();
    float const mean_square = squares / values.size();
    float const variance = mean_square - mean * mean;
    float const sigma = std::sqrt(variance > 0.0f ? variance : mean_square);

    if (!std::isfinite(sigma) || sigma <= 1.0e-12f) {
      values.fill(0.0f);
      return;
    }
    for (float& value : values) value = (value / sigma) * scale;
  };

  if (local_noise_) {
    // Per symbol: the median of the 7 tones other than the strongest.
    std::array<float, kDataSymbols> symbol_noise{};
    for (int symbol = 0; symbol < kDataSymbols; ++symbol) {
      auto const at = static_cast<std::size_t>(symbol);
      int strongest = 0;
      for (int row = 1; row < kToneRows; ++row) {
        if (data_power[static_cast<std::size_t>(row)][at] >
            data_power[static_cast<std::size_t>(strongest)][at]) {
          strongest = row;
        }
      }
      std::array<float, kToneRows - 1> others{};
      std::size_t count = 0;
      for (int row = 0; row < kToneRows; ++row) {
        if (row != strongest) others[count++] = data_power[static_cast<std::size_t>(row)][at];
      }
      std::nth_element(others.begin(), others.begin() + 3, others.end());
      symbol_noise[at] = others[3];
    }
    for (int symbol = 0; symbol < kDataSymbols; ++symbol) {
      // The two data halves are separate stretches of the frame.
      int const low = symbol < 29 ? 0 : 29;
      int const high = symbol < 29 ? 29 : kDataSymbols;
      double sum = 0.0;
      int count = 0;
      for (int near = std::max(low, symbol - kLocalNoiseReach);
           near < std::min(high, symbol + kLocalNoiseReach + 1); ++near) {
        sum += symbol_noise[static_cast<std::size_t>(near)];
        ++count;
      }
      float const local = static_cast<float>(sum / count);
      if (!(local > 0.0f) || !std::isfinite(local)) continue;
      for (int bit = 0; bit < 3; ++bit) {
        auto const at = static_cast<std::size_t>(3 * symbol + bit);
        amplitude_llr[at] /= local;
        logarithmic_llr[at] /= local;
      }
    }
  }

  normalize(amplitude_llr);
  normalize(logarithmic_llr);
  // Later erasure passes modify amplitude_llr. Preserve the full evidence
  // for one optional stronger BP run after the standard decode sequence.
  auto const pristine_amplitude_llr = amplitude_llr;

  std::array<std::int8_t, kPayloadBits> payload{};
  std::array<std::int8_t, kCodeLength> codeword{};

  // Noncoherent block detection over groups of consecutive data symbols
  // (Franke, Somerville and Taylor, QEX July/August 2020). JS8 tones are
  // phase-continuous, so within a block the complex tone values of
  // neighbouring symbols add in phase for the transmitted tone sequence;
  // only the magnitude of each sum is used, so blocks need no common phase.
  // Each bit's metric is the best |sum| over tone sequences with that bit set
  // minus the best with it clear. Built only when needed, for blocks of 3
  // tones (block_llr) and of 2 tones (block2_llr). The paper reads blocks of
  // 1, 2 and 3 tones and notes that shorter blocks hold up better on fading.
  std::array<float, 3 * kDataSymbols> block_llr{};
  std::array<float, 3 * kDataSymbols> block2_llr{};
  auto build_block_llr = [&](int block_symbols, std::array<float, 3 * kDataSymbols>& out) {
    for (int block = 0; block < 2; ++block) {
      int const first_symbol = block == 0 ? 7 : 43;
      int const first_data = block * 29;
      for (int group = 0; group < 29; group += block_symbols) {
        int const n = std::min(block_symbols, 29 - group);
        int const bits = 3 * n;
        std::array<float, 3 * kBlockSymbols> best_one{};
        std::array<float, 3 * kBlockSymbols> best_zero{};
        best_one.fill(-1.0f);
        best_zero.fill(-1.0f);
        for (int sequence = 0; sequence < (1 << bits); ++sequence) {
          std::complex<float> sum{0.0f, 0.0f};
          for (int k = 0; k < n; ++k) {
            int const tone = (sequence >> (3 * (n - 1 - k))) & 7;
            sum += tone_value[static_cast<std::size_t>(tone)]
                             [static_cast<std::size_t>(first_symbol + group + k)];
          }
          float const metric = std::abs(sum);
          for (int bit = 0; bit < bits; ++bit) {
            auto& best = ((sequence >> (bits - 1 - bit)) & 1) ? best_one : best_zero;
            best[static_cast<std::size_t>(bit)] =
                std::max(best[static_cast<std::size_t>(bit)], metric);
          }
        }
        for (int bit = 0; bit < bits; ++bit) {
          out[static_cast<std::size_t>(3 * (first_data + group) + bit)] =
              best_one[static_cast<std::size_t>(bit)] - best_zero[static_cast<std::size_t>(bit)];
        }
      }
    }
    normalize(out);
  };

  // Reports a CRC-valid payload: sync event, frame text, subtraction and SNR.
  auto finish = [&]() -> std::optional<Frame> {
    accepted_payload_ = payload;
    if (sync_stats) {
      events::SyncState event;
      event.kind = events::SyncState::Kind::Decoded;
      event.mode = Mode::event_mode;
      event.frequency = frequency;
      event.dt = refined_offset;
      event.sync.decoded = sync;
      emit(event);
    }

    std::string const text = decoder::decode_message(payload);
    int const type = (payload[72] << 2) | (payload[73] << 1) | payload[74];

    std::array<int, kChannelSymbols> tones{};
    legacy_encode(type, kCostas, text.data(), tones.data());

    if (subtract) {
      auto const reference = make_reference(tones, frequency);
      float const sub_offset = refine_start(reference, refined_offset);
      Subtracted done{frequency, sub_offset, tones, 0, {}};
      subtract_reference(reference, sub_offset, subtract_filter_,
                         &done.amount);
      int const start = static_cast<int>(sub_offset * 12000.0f);
      done.start = start > 0 ? static_cast<std::size_t>(start) : 0;
      subtracted_.push_back(std::move(done));
    }

    float signal_power = 0.0f;
    for (std::size_t i = 0; i < tones.size(); ++i) {
      float const value =
          tone_power[static_cast<std::size_t>(tones[i])][i];
      signal_power += value * value;
    }

    snr = std::max(10.0f * std::log10(std::max(signal_power / linear_base - 1.0f,
                                               1.259e-10f)) - 32.0f,
                   -60.0f);
    if (subtract) {
      // Only a frame strong enough for the re-subtraction keeps its amounts.
      subtracted_.back().snr = snr;
      if (snr < kResubtractMinSnr) subtracted_.back().amount = {};
    }

    return Frame{type, text};
  };

  // Passes 1-5: belief propagation on the standard metrics. Pass 6: retired
  // (see below). Pass 7: belief propagation on the 3-tone block metrics, then
  // on the spread reading with iterative demapping. Passes 8-10:
  // ordered statistics decoding on the standard, 2-tone and 3-tone metrics,
  // as a last resort. Pass 9 runs only with deep decoding: on 400 noise-only
  // files (2026-11-19) it added 32 results reaching the CRC check to the 66 of
  // passes 8 and 10, about 1.5 times the chance of a wrong message. Belief
  // propagation (passes 1-7) brought no noise result to the CRC check.
  // Spread reading (see kSpreadMinShare), built once when first needed.
  std::array<float, 3 * kDataSymbols> spread_llr{};
  std::array<float, kToneRows * kDataSymbols> spread_scores{};
  bool spread_ready = false;
  float spread_share = 0.0f;
  int spread_sync = 0;
  bool spread_built = false;
  auto build_spread = [&]() {
    if (spread_built) return;
    spread_built = true;
    auto energy = [&](int symbol, int tone) -> float {
      auto const s = static_cast<std::size_t>(symbol);
      if (tone < 0) return edge_power[0][s];
      if (tone >= kToneRows) return edge_power[1][s];
      return std::norm(tone_value[static_cast<std::size_t>(tone)][s]);
    };
    double centre = 0.0, side = 0.0, rest = 0.0;
    int rest_count = 0;
    for (std::size_t block = 0; block < kCostas.size(); ++block) {
      for (int column = 0; column < 7; ++column) {
        int const symbol = static_cast<int>(block) * 36 + column;
        int const tone = kCostas[block][static_cast<std::size_t>(column)];
        centre += energy(symbol, tone);
        side += 0.5 * (energy(symbol, tone - 1) + energy(symbol, tone + 1));
        for (int other = 0; other < kToneRows; ++other) {
          if (std::abs(other - tone) > 1) {
            rest += energy(symbol, other);
            ++rest_count;
          }
        }
      }
    }
    double const noise = rest_count ? rest / rest_count : 0.0;
    if (noise <= 0.0) return;
    double const t0 = std::max(0.0, centre / 21.0 - noise) / noise;
    double const t1 = std::max(0.0, side / 21.0 - noise) / noise;
    spread_share = t0 > 0.0 ? static_cast<float>(t1 / t0) : 0.0f;
    double const bold = deep_ ? kSpreadBoldnessDeep : kSpreadBoldness;
    double const w0 = bold * t0 / (1.0 + t0) / noise;
    double const w1 = bold * t1 / (1.0 + t1) / noise;

    // Wide spread reading (see kWideMinSymbolSamples).
    bool wide = false;
    std::vector<float> wide_energy;
    std::array<double, kWideReach<Mode> + 1> wide_weight{};
    if constexpr (Mode::nsps >= kWideMinSymbolSamples) {
      extract_wide_energy(frequency - best_delta, best_delta, best_time, wide_energy);
      auto at = [&](int symbol, int bin) -> double {
        return wide_energy[static_cast<std::size_t>(symbol * kWideBins<Mode> + bin - kWideLow<Mode>)];
      };
      std::array<double, kWideReach<Mode> + 1> sums{};
      double far = 0.0;
      int far_count = 0;
      for (std::size_t block = 0; block < kCostas.size(); ++block) {
        for (int column = 0; column < 7; ++column) {
          int const symbol = static_cast<int>(block) * 36 + column;
          int const tone = kCostas[block][static_cast<std::size_t>(column)];
          sums[0] += at(symbol, tone);
          for (int k = 1; k <= kWideReach<Mode>; ++k) {
            sums[static_cast<std::size_t>(k)] +=
                0.5 * (at(symbol, tone - k) + at(symbol, tone + k));
          }
          for (int bin = kWideLow<Mode>; bin <= kWideHigh<Mode>; ++bin) {
            if (std::abs(bin - tone) >= kWideReach<Mode> + 2) {
              far += at(symbol, bin);
              ++far_count;
            }
          }
        }
      }
      double const wide_noise = far_count ? far / far_count : 0.0;
      if (wide_noise > 0.0) {
        std::array<double, kWideReach<Mode> + 1> t{};
        for (int k = 0; k <= kWideReach<Mode>; ++k) {
          t[static_cast<std::size_t>(k)] =
              std::max(0.0, sums[static_cast<std::size_t>(k)] / 21.0 - wide_noise) / wide_noise;
          wide_weight[static_cast<std::size_t>(k)] =
              t[static_cast<std::size_t>(k)] / (1.0 + t[static_cast<std::size_t>(k)]) / wide_noise;
        }
        wide = t[0] > 0.0 && t[1] / t[0] >= kWideMinShare;
      }
    }

    auto scores = [&](int symbol, std::array<double, kToneRows>& score) {
      for (int tone = 0; tone < kToneRows; ++tone) {
        if (wide) {
          auto bin = [&](int offset) -> double {
            return wide_energy[static_cast<std::size_t>(symbol * kWideBins<Mode> + tone + offset - kWideLow<Mode>)];
          };
          double value = wide_weight[0] * bin(0);
          for (int k = 1; k <= kWideReach<Mode>; ++k) {
            value += wide_weight[static_cast<std::size_t>(k)] * (bin(-k) + bin(k));
          }
          score[static_cast<std::size_t>(tone)] = value;
          continue;
        }
        score[static_cast<std::size_t>(tone)] =
            w0 * energy(symbol, tone) +
            w1 * (energy(symbol, tone - 1) + energy(symbol, tone + 1));
      }
    };
    std::array<double, kToneRows> score{};
    for (std::size_t block = 0; block < kCostas.size(); ++block) {
      for (int column = 0; column < 7; ++column) {
        scores(static_cast<int>(block) * 36 + column, score);
        auto const best = std::max_element(score.begin(), score.end()) - score.begin();
        if (best == kCostas[block][static_cast<std::size_t>(column)]) ++spread_sync;
      }
    }
    for (int data = 0; data < kDataSymbols; ++data) {
      scores(data < 29 ? 7 + data : 43 + (data - 29), score);
      double const top = *std::max_element(score.begin(), score.end());
      for (int tone = 0; tone < kToneRows; ++tone) {
        spread_scores[static_cast<std::size_t>(kToneRows * data + tone)] =
            static_cast<float>(score[static_cast<std::size_t>(tone)] - top);
      }
      for (int bit = 0; bit < 3; ++bit) {
        double one = 0.0, zero = 0.0;
        for (int tone = 0; tone < kToneRows; ++tone) {
          double const weight = std::exp(score[static_cast<std::size_t>(tone)] - top);
          ((tone >> (2 - bit)) & 1 ? one : zero) += weight;
        }
        spread_llr[static_cast<std::size_t>(3 * data + bit)] = static_cast<float>(
            std::clamp(std::log((one + 1e-300) / (zero + 1e-300)), -20.0, 20.0));
      }
    }
    spread_ready = true;
  };

  if (weak_sync) {
    build_spread();
    if (!spread_ready || spread_sync < kWeakSyncMinSpread) return std::nullopt;
    if (sync_stats) {
      events::SyncState event;
      event.kind = events::SyncState::Kind::Candidate;
      event.mode = Mode::event_mode;
      event.frequency = frequency;
      event.dt = offset;
      event.sync.candidate = sync_matches;
      emit(event);
    }
  }

  // List round (see kListMaxShare): score against every listed frame.
  if (list_only_) {
    if (sync_matches < kListMinSync || list_frames_.empty()) return std::nullopt;
    build_block_llr(3, block_llr);
    float evidence_one = 0.0f;
    float evidence_three = 0.0f;
    for (float value : pristine_amplitude_llr) evidence_one += std::abs(value);
    for (float value : block_llr) evidence_three += std::abs(value);
    if (!(evidence_one > 0.0f) || !(evidence_three > 0.0f)) return std::nullopt;
    float best = 3.0f;
    float runner_up = 3.0f;
    std::size_t which = 0;
    for (std::size_t entry = 0; entry < list_frames_.size(); ++entry) {
      auto const& sign = list_frames_[entry];
      float dot_one = 0.0f;
      float dot_three = 0.0f;
      for (std::size_t i = 0; i < static_cast<std::size_t>(kCodeLength); ++i) {
        dot_one += pristine_amplitude_llr[i] * sign[i];
        dot_three += block_llr[i] * sign[i];
      }
      float const share = std::min(0.5f * (evidence_one - dot_one) / evidence_one,
                                   0.5f * (evidence_three - dot_three) / evidence_three);
      if (share < best) {
        runner_up = best;
        best = share;
        which = entry;
      } else if (share < runner_up) {
        runner_up = share;
      }
    }
    if (best > kListMaxShare || runner_up < kListMinRunnerUp * best) return std::nullopt;
    auto const& sign = list_frames_[which];
    hard_errors = 0;
    for (std::size_t i = 0; i < static_cast<std::size_t>(kCodeLength); ++i) {
      codeword[i] = sign[i] > 0.0f ? 1 : 0;
      if ((pristine_amplitude_llr[i] > 0.0f) != (codeword[i] != 0)) ++hard_errors;
    }
    for (std::size_t i = 0; i < kPayloadBits; ++i) payload[i] = codeword[kPayloadBits + i];
    snr = -99.0f;
    if (!decoder::crc_ok(payload) || !frame_readable(payload) ||
        !sender_time_ok(payload, offset) ||
        different_frame_near(frequency, offset, decoder::decode_message(payload))) {
      hard_errors = -1;
      return std::nullopt;
    }
    return finish();
  }

  // Tone-noise retry (see kToneNoiseSpread): this reading and belief
  // propagation only.
  if (tone_noise_) {
    if (sync_matches < kOsdMinSyncMatches) return std::nullopt;
    auto power = [&](int symbol, int tone) -> double {
      return std::norm(std::complex<double>(
          tone_value[static_cast<std::size_t>(tone)][static_cast<std::size_t>(symbol)]));
    };
    auto pilot_tone = [&](int symbol) -> int {
      int const column = symbol % 36;
      return column < 7 ? kCostas[static_cast<std::size_t>(symbol / 36)]
                                 [static_cast<std::size_t>(column)]
                        : -1;
    };
    for (int symbol = 0; symbol < kChannelSymbols; ++symbol) {
      for (int tone = 0; tone < kToneRows; ++tone) {
        if (!std::isfinite(power(symbol, tone))) return std::nullopt;
      }
    }
    auto median = [](std::vector<double> values) {
      auto middle = values.begin() + static_cast<std::ptrdiff_t>(values.size() / 2);
      std::nth_element(values.begin(), middle, values.end());
      return *middle;
    };

    // Noise per tone: median power over the frame, the known sync tone left
    // out, as a mean (median / ln 2 for exponential power); drawn 15% toward
    // the median tone and kept within 0.25 to 64 times it.
    std::array<double, kToneRows> variance{};
    std::vector<double> values;
    values.reserve(kChannelSymbols);
    for (int tone = 0; tone < kToneRows; ++tone) {
      values.clear();
      for (int symbol = 0; symbol < kChannelSymbols; ++symbol) {
        if (pilot_tone(symbol) != tone) values.push_back(power(symbol, tone));
      }
      variance[static_cast<std::size_t>(tone)] = median(values) / std::log(2.0);
    }
    double const pooled = median(std::vector<double>(variance.begin(), variance.end()));
    if (!(pooled > std::numeric_limits<double>::min()) || !std::isfinite(pooled)) {
      return std::nullopt;
    }
    for (auto& value : variance) {
      value = std::clamp(0.85 * value + 0.15 * pooled, 0.25 * pooled, 64.0 * pooled);
    }
    // Signal power: median over the 21 sync tones of power above its noise.
    values.clear();
    for (std::size_t block = 0; block < kCostas.size(); ++block) {
      for (int column = 0; column < 7; ++column) {
        int const symbol = static_cast<int>(block) * 36 + column;
        int const tone = kCostas[block][static_cast<std::size_t>(column)];
        values.push_back(std::max(0.0, power(symbol, tone) -
                                           variance[static_cast<std::size_t>(tone)]));
      }
    }
    double const signal = median(values);
    if (!(signal > 0.0) || !std::isfinite(signal)) return std::nullopt;

    // Bursts: per symbol, the 4th weakest of the tones (the known sync tone
    // left out) against its tone noise, over its expected value for unit
    // exponential power; a symbol over twice the frame's median gets its
    // noise raised by 0.75 per unit above that, at most 32 times.
    std::array<double, kChannelSymbols> burst{};
    for (int symbol = 0; symbol < kChannelSymbols; ++symbol) {
      int const pilot = pilot_tone(symbol);
      std::array<double, kToneRows> ratios{};
      std::size_t used = 0;
      for (int tone = 0; tone < kToneRows; ++tone) {
        if (tone == pilot) continue;
        ratios[used++] = power(symbol, tone) / variance[static_cast<std::size_t>(tone)];
      }
      std::nth_element(ratios.begin(), ratios.begin() + 3, ratios.begin() + used);
      double const expected = pilot >= 0 ? 1.0 / 7 + 1.0 / 6 + 1.0 / 5 + 1.0 / 4
                                         : 1.0 / 8 + 1.0 / 7 + 1.0 / 6 + 1.0 / 5;
      burst[static_cast<std::size_t>(symbol)] = ratios[3] / expected;
    }
    double const reference = median(std::vector<double>(burst.begin(), burst.end()));
    if (!(reference > 0.0) || !std::isfinite(reference)) return std::nullopt;
    bool burst_hit = false;
    for (int symbol = 0; symbol < kChannelSymbols; ++symbol) {
      auto& factor = burst[static_cast<std::size_t>(symbol)];
      factor = 1.0 + std::min(31.0, 0.75 * std::max(0.0, factor / reference - 2.0));
      burst_hit |= pilot_tone(symbol) < 0 && symbol < 72 && factor >= 2.0;
    }
    auto const [quietest, loudest] = std::minmax_element(variance.begin(), variance.end());
    if (!burst_hit && *loudest < kToneNoiseSpread * *quietest) return std::nullopt;

    // Each tone scored as "the signal is here" against its own noise.
    std::array<float, 3 * kDataSymbols> tone_llr{};
    int data = 0;
    for (int symbol = 0; symbol < 72; ++symbol) {
      if (symbol % 36 < 7) continue;
      std::array<double, kToneRows> score{};
      for (int tone = 0; tone < kToneRows; ++tone) {
        double const noise =
            variance[static_cast<std::size_t>(tone)] * burst[static_cast<std::size_t>(symbol)];
        score[static_cast<std::size_t>(tone)] =
            power(symbol, tone) / noise * (signal / (signal + noise)) - std::log1p(signal / noise);
      }
      double const top = *std::max_element(score.begin(), score.end());
      for (int bit = 0; bit < 3; ++bit) {
        double one = 0.0, zero = 0.0;
        for (int tone = 0; tone < kToneRows; ++tone) {
          double const weight = std::exp(score[static_cast<std::size_t>(tone)] - top);
          ((tone >> (2 - bit)) & 1 ? one : zero) += weight;
        }
        tone_llr[static_cast<std::size_t>(3 * data + bit)] = static_cast<float>(
            std::clamp(std::log((one + 1e-300) / (zero + 1e-300)), -20.0, 20.0));
      }
      ++data;
    }

    tone_noise_tried_ = true;
    hard_errors = decoder::belief_propagation(tone_llr, payload, codeword);
    snr = -99.0f;
    bool const acceptable = hard_errors >= 0 && hard_errors < 60 &&
                            !(sync < 2.0f && hard_errors > 35) &&
                            !std::all_of(codeword.begin(), codeword.end(),
                                         [](std::int8_t bit) { return bit == 0; }) &&
                            decoder::crc_ok(payload) && frame_readable(payload) &&
                            !different_frame_near(frequency, offset,
                                                  decoder::decode_message(payload));
    if (!acceptable) {
      hard_errors = -1;
      return std::nullopt;
    }
    return finish();
  }

  for (int pass = 1; pass <= 11; ++pass) {
    // The hint round runs the answered-station hints only.
    if (answered_only_) break;
    std::array<float, 3 * kDataSymbols> rescue_llr{};
    if (pass == 9 && !deep_) continue;
    // No last try in the leftover pass (see kLeftoverSyncShare).
    if (pass >= 8 && leftover_pass_) continue;
    if (pass >= 8) {
      // Ordered statistics decoding always returns its closest codeword, so
      // accept it only with good Costas sync and a small discrepancy
      // relative to the total evidence; the CRC check below still applies.
      // On noise-only audio these two limits pass about 3% of attempts
      // before the CRC. Pass 11 uses the spread reading's own sync count.
      if (pass <= 10 && sync_matches < kOsdMinSyncMatches) continue;
      if (pass == 10 && !deep_ && sync_matches < kBlockOsdMinSyncMatches) continue;
      if (pass == 11) {
        build_spread();
        if (spread_share < kSpreadMinShare || spread_sync < kSpreadMinSync) continue;
      }
      if (pass == 9) build_block_llr(2, block2_llr);
      auto const& evidence_llr = pass == 8 ? pristine_amplitude_llr
                                 : pass == 9 ? block2_llr
                                 : pass == 10 ? block_llr : spread_llr;
      float discrepancy = 0.0f;
      float runner_up = 0.0f;
      float evidence = 0.0f;
      for (float value : evidence_llr) evidence += std::abs(value);
      std::array<float, 3 * kDataSymbols> refined{};
      if (kRefineRounds > 0) {
        // Deep, pass 11, tones 10 Hz apart or closer (not Turbo): the
        // ordering rounds also redo the tone reading (iterative demapping).
        // Candidates are still scored against the plain spread reading.
        bool const demap = deep_ && pass == 11 && Mode::nsps >= kSpreadDemapMinSymbolSamples;
        decoder::refine_reliabilities(evidence_llr, kRefineRounds, kRefineFeedback, refined,
                                      demap ? &spread_scores : nullptr);
      }
      hard_errors = decoder::ordered_statistics_decode(
          evidence_llr, payload, codeword, kOsdOrder, &discrepancy, true, &runner_up,
          kRefineRounds > 0 ? &refined : nullptr);
      if (hard_errors < 0 || evidence <= 0.0f ||
          discrepancy > kOsdMaxDiscrepancy * evidence) {
        continue;
      }
      if (runner_up - discrepancy < kOsdMinRunnerUpGap * evidence) continue;
    } else if (pass == 6) {
      // Retired 2026-11-20: belief propagation on the 2-tone reading added 4
      // of 3,132 messages once pass 7's iterative demapping was in (research
      // note, section 5). The 2-tone reading is still built for pass 9.
      continue;
    } else if (pass == 7) {
      build_block_llr(3, block_llr);
      hard_errors = decoder::belief_propagation(block_llr, payload, codeword);
      if (hard_errors < 0) {
        // Iterative demapping on the spread reading, for every candidate:
        // with no spread its neighbour weight is near zero and it reads each
        // tone on its own.
        build_spread();
        if (spread_ready) {
          hard_errors = decoder::belief_propagation(spread_llr, payload, codeword, 60, true,
                                                    &spread_scores);
        }
      }
    } else if (pass == 5) {
      // Rare weak candidates may need more iterations after the early-stall
      // heuristic fires. Bound that work per receive frame and require solid
      // fine Costas synchronization rather than lowering sync thresholds.
      if (sync_matches < 9 || rescue_budget <= 0) continue;
      --rescue_budget;
      rescue_llr = pristine_amplitude_llr;
      for (auto& value : rescue_llr) value *= 1.5f;
    } else if (pass == 3) {
      std::fill(amplitude_llr.begin(), amplitude_llr.begin() + 24, 0.0f);
    } else if (pass == 4) {
      std::fill(amplitude_llr.begin() + 24, amplitude_llr.begin() + 48, 0.0f);
    }

    if (pass <= 5) {
      auto const& llr = (pass == 5) ? rescue_llr
                        : (pass == 2) ? logarithmic_llr : amplitude_llr;
      hard_errors = pass == 5
          ? decoder::belief_propagation(llr, payload, codeword, 150, false)
          : decoder::belief_propagation(llr, payload, codeword);
    }
    snr = -99.0f;

    if (std::all_of(codeword.begin(), codeword.end(),
                    [](std::int8_t bit) { return bit == 0; })) {
      continue;
    }

    // Ordered statistics results were judged by their own limits above.
    bool const acceptable = pass >= 8 ? hard_errors >= 0 :
        hard_errors >= 0 && hard_errors < 60 &&
        !(sync < 2.0f && hard_errors > 35) &&
        !(pass > 2 && hard_errors > 39) &&
        !(pass == 4 && hard_errors > 30);

    if (!acceptable) {
      hard_errors = -1;
      continue;
    }

    if (!decoder::crc_ok(payload)) continue;
    if (!frame_readable(payload)) continue;
    if (pass >= 8 && different_frame_near(frequency, offset, decoder::decode_message(payload))) {
      continue;
    }

    return finish();
  }

  // Callsign hints: retry a weak signal that failed every pass above as a
  // directed frame whose callsigns are known (see DecodeState). Each hint
  // fixes its bits as certain, then belief propagation and ordered
  // statistics decoding solve the remaining bits. A result must keep the
  // hinted bits, pass the CRC and stay within the discrepancy limit measured
  // against the received evidence.
  //
  // In the hint round (answered_only_) the hints are the answered-station
  // hints instead; see kHeartbeatSnrCommand for what runs in each mode.
  auto const& active_hints = answered_only_ ? answered_hints_ : hints_;
  if (active_hints.empty() || sync_matches < kOsdMinSyncMatches) return std::nullopt;
  // The passes above built the 3-tone reading; the hint round skipped them.
  if (answered_only_) build_block_llr(3, block_llr);

  using Evidence = std::array<float, 3 * kDataSymbols>;
  for (Evidence const* evidence_llr :
       {static_cast<Evidence const*>(&pristine_amplitude_llr),
        static_cast<Evidence const*>(&block_llr)}) {
    float evidence = 0.0f;
    float strongest = 0.0f;
    for (float value : *evidence_llr) {
      evidence += std::abs(value);
      strongest = std::max(strongest, std::abs(value));
    }
    if (evidence <= 0.0f) continue;
    float const certain = 4.0f * strongest + 10.0f;

    for (auto const& hint : active_hints) {
      auto hinted_llr = *evidence_llr;
      for (std::size_t bit = 0; bit < kPayloadBits; ++bit) {
        if (hint[bit] < 0) continue;
        hinted_llr[kPayloadBits + bit] = hint[bit] ? certain : -certain;
      }

      // The hinted bits must survive, and a directed frame must be well
      // formed: its 6-bit number field (payload 66-71) is 0 unless the 5-bit
      // command (payload 59-63) is SNR (25) or HEARTBEAT SNR (29).
      auto keeps_hint = [&] {
        for (std::size_t bit = 0; bit < kPayloadBits; ++bit) {
          if (hint[bit] >= 0 && payload[bit] != hint[bit]) return false;
        }
        if (payload[0] != 0 || payload[1] != 1 || payload[2] != 1) return true;
        int command = 0;
        for (std::size_t bit = 59; bit < 64; ++bit) command = (command << 1) | payload[bit];
        int number = 0;
        for (std::size_t bit = 66; bit < 72; ++bit) number = (number << 1) | payload[bit];
        return number == 0 || command == 25 || command == 29;
      };
      auto within_limit = [&] {
        float discrepancy = 0.0f;
        hard_errors = 0;
        for (std::size_t i = 0; i < kCodeLength; ++i) {
          if (((*evidence_llr)[i] > 0.0f) != (codeword[i] != 0)) {
            discrepancy += std::abs((*evidence_llr)[i]);
            ++hard_errors;
          }
        }
        return discrepancy <= kHintMaxDiscrepancy * evidence;
      };

      // Belief propagation is tried on the standard metrics only; on the
      // block-detection metrics it found nothing that ordered statistics
      // decoding missed.
      // Hint round, Normal mode: belief propagation on both readings and no
      // ordered statistics decoding. Hint round, Deep: as the callsign hints.
      bool const block = evidence_llr == &block_llr;
      bool const safe_round = answered_only_ && !deep_;
      for (int method = (block && !safe_round) ? 1 : 0; method < 2; ++method) {
        if (safe_round && method == 1) continue;
        float unused = 0.0f;
        int const result = method == 0
            ? decoder::belief_propagation(hinted_llr, payload, codeword)
            : decoder::ordered_statistics_decode(hinted_llr, payload, codeword,
                                                 kOsdOrder, &unused);
        if (result < 0 || !keeps_hint() || !decoder::crc_ok(payload) ||
            !frame_readable(payload) || !within_limit() ||
            !sender_time_ok(payload, offset)) {
          continue;
        }
        if (answered_only_ &&
            different_frame_near(frequency, offset, decoder::decode_message(payload))) {
          continue;
        }
        return finish();
      }
    }
  }

  hard_errors = -1;
  return std::nullopt;
}

template <typename Mode>
void ChannelDecoder<Mode>::build_hints(dec_data const& data) {
  hints_.clear();
  heard_times_.clear();
  // Callsigns keep their "/P" flag (kHintPortable) here.
  std::uint32_t const own = data.hint_own_call & (0x0FFFFFFFu | kHintPortable);

  std::vector<std::uint32_t> heard;
  for (std::size_t index = 0; index < data.hint_heard_calls.size(); ++index) {
    std::uint32_t const call = data.hint_heard_calls[index] & (0x0FFFFFFFu | kHintPortable);
    std::uint32_t const base = call & 0x0FFFFFFFu;
    if (base == 0 || base == (own & 0x0FFFFFFFu)) continue;
    if (std::find_if(heard.begin(), heard.end(), [&](std::uint32_t earlier) {
          return (earlier & 0x0FFFFFFFu) == base;
        }) != heard.end()) {
      continue;
    }
    heard.push_back(call);
    if (index < data.hint_heard_dt.size() && std::isfinite(data.hint_heard_dt[index])) {
      heard_times_.emplace_back(base, data.hint_heard_dt[index]);
    }
    if (heard.size() == kHintMaxHeard) break;
  }

  // Directed frame: 3-bit frame type 3, then the 28-bit from and to
  // callsigns, most significant bit first, and their "/P" flags (payload 64
  // from, 65 to). It always opens a transmission: first-frame flag set
  // (payload 74), data flag clear (payload 72).
  auto directed = [&](std::uint32_t from, std::uint32_t to) {
    std::array<std::int8_t, kPayloadBits> hint;
    hint.fill(-1);
    hint[0] = 0;
    hint[1] = 1;
    hint[2] = 1;
    hint[72] = 0;
    hint[74] = 1;
    auto put = [&](std::size_t first, std::size_t portable_bit, std::uint32_t call) {
      for (std::size_t i = 0; i < 28; ++i) {
        hint[first + i] = static_cast<std::int8_t>((call >> (27 - i)) & 1u);
      }
      hint[portable_bit] = (call & kHintPortable) != 0 ? 1 : 0;
    };
    if (from != 0) put(3, 64, from);
    if (to != 0) put(31, 65, to);
    hints_.push_back(hint);
  };

  // Most specific first: heard station to me, anyone to me, heard station to
  // anyone.
  if (own != 0) {
    for (std::uint32_t call : heard) directed(call, own);
    directed(0, own);
  }
  for (std::uint32_t call : heard) directed(call, 0);

  // Heard stroked callsigns (DecodeState::hint_heard_texts). Such a station
  // opens each transmission with its callsign as 50-bit text: a heartbeat or
  // CQ frame (type 0) or an identity frame (type 1). The hint fixes type bits
  // 0 and 1 (bit 2 free: either kind), the text exactly as heard (payload
  // 3-52), data flag clear (72) and first-frame flag set (74).
  heard_text_times_.clear();
  std::vector<std::uint64_t> texts;
  for (std::size_t index = 0; index < data.hint_heard_texts.size(); ++index) {
    std::uint64_t const text = data.hint_heard_texts[index] & ((std::uint64_t{1} << 50) - 1);
    if (text == 0 || std::find(texts.begin(), texts.end(), text) != texts.end()) continue;
    texts.push_back(text);
    if (index < data.hint_heard_text_dt.size() && std::isfinite(data.hint_heard_text_dt[index])) {
      heard_text_times_.emplace_back(text, data.hint_heard_text_dt[index]);
    }
    std::array<std::int8_t, kPayloadBits> hint;
    hint.fill(-1);
    hint[0] = 0;
    hint[1] = 0;
    for (std::size_t i = 0; i < 50; ++i) {
      hint[3 + i] = static_cast<std::int8_t>((text >> (49 - i)) & 1u);
    }
    hint[72] = 0;
    hint[74] = 1;
    hints_.push_back(hint);
    if (texts.size() == kHintMaxHeard) break;
  }
}

// ---------------------------------------------------------------------------
// Signal reconstruction
// ---------------------------------------------------------------------------

template <typename Mode>
float ChannelDecoder<Mode>::refine_start(std::vector<std::complex<float>> const& reference,
                                         float offset) const {
  int const base = static_cast<int>(std::lround(offset * 12000.0f));
  auto score = [&](int start) {
    double total = 0.0;
    for (int symbol = 0; symbol < kChannelSymbols; ++symbol) {
      int const r0 = symbol * Mode::nsps;
      std::complex<float> acc{0.0f, 0.0f};
      for (int i = 0; i < Mode::nsps; ++i) {
        int const k = start + r0 + i;
        if (k < 0 || k >= Mode::nmax) continue;
        acc += samples_[static_cast<std::size_t>(k)] *
               std::conj(reference[static_cast<std::size_t>(r0 + i)]);
      }
      total += std::norm(acc);
    }
    return total;
  };
  // A little over half a downsampled sample each way: coarse steps, then
  // every sample around the best coarse step.
  int const half = Mode::nsps / 64 + 6;
  int const coarse = std::max(1, Mode::nsps / 384);
  int best = base;
  double best_score = score(base);
  for (int d = -half; d <= half; d += coarse) {
    double const value = score(base + d);
    if (value > best_score) {
      best_score = value;
      best = base + d;
    }
  }
  int const centre = best;
  for (int d = -coarse + 1; d < coarse; ++d) {
    if (d == 0) continue;
    double const value = score(centre + d);
    if (value > best_score) {
      best_score = value;
      best = centre + d;
    }
  }
  // subtract_reference truncates offset * 12000; keep it on sample `best`.
  return (static_cast<float>(best) + (best >= 0 ? 0.25f : -0.25f)) / 12000.0f;
}

template <typename Mode>
std::vector<std::complex<float>> ChannelDecoder<Mode>::make_reference(
    std::array<int, kChannelSymbols> const& tones, float frequency) {
  float const carrier = kTau * frequency / 12000.0f;
  float phase = 0.0f;

  std::vector<std::complex<float>> reference;
  reference.reserve(kChannelSymbols * Mode::nsps);

  for (int symbol = 0; symbol < kChannelSymbols; ++symbol) {
    float const step = carrier + kTau * static_cast<float>(tones[static_cast<std::size_t>(symbol)]) /
                                      Mode::nsps;
    for (int i = 0; i < Mode::nsps; ++i) {
      reference.push_back(std::polar(1.0f, phase));
      phase = std::fmod(phase + step, kTau);
    }
  }
  return reference;
}

template <typename Mode>
void ChannelDecoder<Mode>::subtract_reference(
    std::vector<std::complex<float>> const& reference, float offset,
    std::array<std::complex<float>, Mode::nmax> const& filter, std::vector<float>* record) {
  int const start = static_cast<int>(offset * 12000.0f);
  std::size_t const reference_start =
      start < 0 ? static_cast<std::size_t>(-start) : 0;
  std::size_t const signal_start = start > 0 ? static_cast<std::size_t>(start) : 0;

  if (reference_start >= reference.size() || signal_start >= samples_.size()) return;

  std::size_t const count =
      std::min(reference.size() - reference_start, samples_.size() - signal_start);

  for (std::size_t i = 0; i < count; ++i) {
    subtract_work_[i] = samples_[signal_start + i] * std::conj(reference[reference_start + i]);
  }
  std::fill(subtract_work_.begin() + static_cast<std::ptrdiff_t>(count),
            subtract_work_.end(), kZero);

  pocketfft::c2c<float>(shape_t{static_cast<std::size_t>(Mode::nmax)},
                        stride_t{kComplexStride}, stride_t{kComplexStride},
                        shape_t{0}, true, subtract_work_.data(),
                        subtract_work_.data(), 1.0f, 1);

  for (std::size_t i = 0; i < subtract_work_.size(); ++i) {
    subtract_work_[i] *= filter[i];
  }

  // The frequency-domain subtraction filter is already normalized by
  // 1/N when it is constructed. As with FFTW_BACKWARD, the inverse here is
  // unscaled; normalizing again would leave only 1/N of the cancellation
  // signal and mask weaker stations during later decode passes.
  pocketfft::c2c<float>(shape_t{static_cast<std::size_t>(Mode::nmax)},
                        stride_t{kComplexStride}, stride_t{kComplexStride},
                        shape_t{0}, false, subtract_work_.data(),
                        subtract_work_.data(), 1.0f, 1);

  if (record) record->resize(count);
  for (std::size_t i = 0; i < count; ++i) {
    float const amount = 2.0f * std::real(subtract_work_[i] * reference[reference_start + i]);
    samples_[signal_start + i] -= amount;
    if (record) (*record)[i] = amount;
  }
}

// ---------------------------------------------------------------------------
// Frame entry point
// ---------------------------------------------------------------------------

template <typename Mode>
std::size_t ChannelDecoder<Mode>::operator()(dec_data const& data, int position,
                                             int size, EventEmitter emit) {
  int const pos = std::max(0, position);
  int const count = std::clamp(size, 0, Mode::nmax);
  if (pos >= kJs8NtMax * kJs8RxSampleRate || count == 0) return 0;

  if (data.params.syncStats) emit(events::SyncStart{pos, count});

  samples_.fill(0.0f);

  int const available = kJs8NtMax * kJs8RxSampleRate - pos;
  if (available < count) {
    int const first = available;
    int const second = count - first;

    for (int i = 0; i < first; ++i) {
      samples_[static_cast<std::size_t>(i)] =
          static_cast<float>(data.samples[static_cast<std::size_t>(pos + i)]);
    }
    for (int i = 0; i < second; ++i) {
      samples_[static_cast<std::size_t>(first + i)] =
          static_cast<float>(data.samples[static_cast<std::size_t>(i)]);
    }
  } else {
    for (int i = 0; i < count; ++i) {
      samples_[static_cast<std::size_t>(i)] =
          static_cast<float>(data.samples[static_cast<std::size_t>(pos + i)]);
    }
  }

  Frame::Map decoded;
  reported_.clear();
  subtracted_.clear();
  answered_hints_.clear();
  answered_calls_.clear();
  answered_only_ = false;
  // Candidates that failed with enough sync for a hint (frequency, offset).
  std::vector<std::pair<float, float>> hint_spots;
  // Candidates that failed with enough sync for the list round.
  std::vector<std::pair<float, float>> list_spots;
  int rescue_budget = 32;
  build_hints(data);
  deep_ = data.params.deep;

  // Passes 1 to 3 as before; pass 4 is the leftover pass (see
  // kLeftoverSyncShare). When the ordinary passes stop early (no candidates,
  // or a pass that decoded nothing new), the leftover pass still runs.
  for (int pass = 1; pass <= 4; ++pass) {
    leftover_pass_ = pass == 4;
    if (leftover_pass_) {
      min_sync_ = kMinSync * kLeftoverSyncShare;
      max_sync_ = kMinSync;
    }
    auto candidates = find_candidates(data.params.nfa, data.params.nfb);
    min_sync_ = kMinSync;
    max_sync_ = std::numeric_limits<float>::infinity();
    if (candidates.empty()) {
      if (!leftover_pass_) {
        pass = 3;
        continue;
      }
      break;
    }

    int const preferred = data.params.nfqso;
    std::sort(candidates.begin(), candidates.end(),
              [preferred](Candidate const& a, Candidate const& b) {
                float const da = std::abs(a.frequency - preferred);
                float const db = std::abs(b.frequency - preferred);
                if (da < 10.0f && db >= 10.0f) return true;
                if (db < 10.0f && da >= 10.0f) return false;
                return std::tie(da, a.frequency) < std::tie(db, b.frequency);
              });

    prepare_baseband();

    bool const subtract = pass < 3;
    bool improved = false;

    for (auto candidate : candidates) {
      float frequency = candidate.frequency;
      float offset = candidate.offset;
      int hard_errors = -1;
      float snr = 0.0f;
      candidate_sync_matches_ = 0;

      auto frame = attempt_decode(data.params.syncStats, subtract, frequency,
                                  offset, hard_errors, snr, rescue_budget, emit);
      // Deep, Normal and Slow speeds: a candidate that fails is decoded once
      // more with the smoothed fit (see kFitSmoothShare).
      if (!frame && deep_ && Mode::nsps >= kWideMinSymbolSamples) {
        frequency = candidate.frequency;
        offset = candidate.offset;
        hard_errors = -1;
        snr = 0.0f;
        smooth_fit_ = true;
        frame = attempt_decode(data.params.syncStats, subtract, frequency,
                               offset, hard_errors, snr, rescue_budget, emit);
        smooth_fit_ = false;
      }
      // A strong-sync candidate that still fails: once more with local-noise
      // readings (see kLocalNoiseMinSync).
      if (!frame && last_sync_matches_ >= kLocalNoiseMinSync) {
        frequency = candidate.frequency;
        offset = candidate.offset;
        hard_errors = -1;
        snr = 0.0f;
        int retry_rescues = rescue_budget;
        local_noise_ = true;
        frame = attempt_decode(data.params.syncStats, subtract, frequency,
                               offset, hard_errors, snr, retry_rescues, emit);
        local_noise_ = false;
      }
      if (!frame) {
        if (candidate_sync_matches_ >= kOsdMinSyncMatches) {
          hint_spots.emplace_back(candidate.frequency, candidate.offset);
        }
        if (candidate_sync_matches_ >= kListMinSync) {
          list_spots.emplace_back(candidate.frequency, candidate.offset);
        }
        continue;
      }
      learn_answered_station();

      int const rounded_snr = static_cast<int>(std::round(snr));
      auto [slot, inserted] = decoded.try_emplace(std::move(*frame), rounded_snr);
      if (!inserted && slot->second >= rounded_snr) continue;

      improved = true;
      if (!inserted) slot->second = rounded_snr;

      emit(events::Decoded{data.params.utc,
                           rounded_snr,
                           offset - Mode::start_seconds,
                           frequency,
                           slot->first.text,
                           slot->first.type,
                           1.0f - hard_errors / 60.0f,
                           Mode::event_mode});
      reported_.push_back({frequency, offset, slot->first.text});
    }

    if (!improved) {
      if (!leftover_pass_) {
        pass = 3;
        continue;
      }
      break;
    }
  }
  leftover_pass_ = false;

  // Re-subtraction round (see kResubtractTones): every subtraction of a frame
  // at kResubtractMinSnr or stronger is put back and done again, in the same
  // order, with the shorter window; then the candidates next to such a frame
  // are searched for again and decoded, without further subtraction. A
  // candidate on a reported frame (within kLastTryNearHz and
  // kResubtractSkipSeconds) is skipped. The audio is put back afterwards, so
  // the rounds below see what the passes left.
  auto const strong = [](Subtracted const& done) { return done.snr >= kResubtractMinSnr; };
  if (Mode::filter_length != kFilterLength &&
      std::any_of(subtracted_.begin(), subtracted_.end(), strong)) {
    float const reach = kResubtractTones * 12000.0f / Mode::nsps;
    std::vector<float> const passes_left(samples_.begin(), samples_.end());
    for (auto const& done : subtracted_) {
      if (!strong(done)) continue;
      for (std::size_t i = 0; i < done.amount.size(); ++i) {
        samples_[done.start + i] += done.amount[i];
      }
    }
    for (auto const& done : subtracted_) {
      if (!strong(done)) continue;
      subtract_reference(make_reference(done.tones, done.frequency), done.offset, short_filter_,
                         nullptr);
    }

    auto candidates = find_candidates(data.params.nfa, data.params.nfb);
    std::sort(candidates.begin(), candidates.end(),
              [](Candidate const& a, Candidate const& b) { return a.score > b.score; });
    prepare_baseband();
    int tries = kResubtractTries;
    for (auto const& candidate : candidates) {
      if (tries <= 0) break;
      bool next_to = false;
      for (auto const& done : subtracted_) {
        if (strong(done) && std::abs(done.frequency - candidate.frequency) < reach) {
          next_to = true;
          break;
        }
      }
      if (!next_to) continue;
      bool on_reported = false;
      for (auto const& frame : reported_) {
        if (std::abs(frame.frequency - candidate.frequency) <= kLastTryNearHz &&
            std::abs(frame.offset - candidate.offset) <= kResubtractSkipSeconds) {
          on_reported = true;
          break;
        }
      }
      if (on_reported) continue;
      --tries;

      float frequency = candidate.frequency;
      float offset = candidate.offset;
      int hard_errors = -1;
      float snr = 0.0f;
      int retry_rescues = rescue_budget;
      auto frame = attempt_decode(data.params.syncStats, false, frequency, offset,
                                  hard_errors, snr, retry_rescues, emit);
      if (!frame) continue;

      int const rounded_snr = static_cast<int>(std::round(snr));
      auto [slot, inserted] = decoded.try_emplace(std::move(*frame), rounded_snr);
      if (!inserted) continue;
      learn_answered_station();

      emit(events::Decoded{data.params.utc,
                           rounded_snr,
                           offset - Mode::start_seconds,
                           frequency,
                           slot->first.text,
                           slot->first.type,
                           1.0f - hard_errors / 60.0f,
                           Mode::event_mode});
      reported_.push_back({frequency, offset, slot->first.text});
    }
    std::copy(passes_left.begin(), passes_left.end(), samples_.begin());
  }

  // Tone-noise round (see kToneNoiseSpread): the failed candidates once more,
  // on the audio as the passes left it, each tone scored against its own
  // noise. No subtraction. A candidate found again in a later pass is tried
  // once. Before the hint round, so a heartbeat reply found here names its
  // answered station for that round.
  if (!hint_spots.empty()) {
    prepare_baseband();
    tone_noise_ = true;
    int tries = kToneNoiseTries;
    std::vector<std::pair<float, float>> tried;
    for (auto const& spot : hint_spots) {
      if (tries <= 0) break;
      bool seen = false;
      for (auto const& earlier : tried) {
        if (std::abs(earlier.first - spot.first) < 0.5f &&
            std::abs(earlier.second - spot.second) < 0.01f) {
          seen = true;
          break;
        }
      }
      if (seen) continue;
      tried.push_back(spot);

      float frequency = spot.first;
      float offset = spot.second;
      int hard_errors = -1;
      float snr = 0.0f;
      int no_rescues = 0;
      tone_noise_tried_ = false;
      auto frame = attempt_decode(data.params.syncStats, false, frequency, offset,
                                  hard_errors, snr, no_rescues, emit);
      if (tone_noise_tried_) --tries;
      if (!frame) continue;

      int const rounded_snr = static_cast<int>(std::round(snr));
      auto [slot, inserted] = decoded.try_emplace(std::move(*frame), rounded_snr);
      if (!inserted) continue;
      learn_answered_station();

      emit(events::Decoded{data.params.utc,
                           rounded_snr,
                           offset - Mode::start_seconds,
                           frequency,
                           slot->first.text,
                           slot->first.type,
                           1.0f - hard_errors / 60.0f,
                           Mode::event_mode});
      reported_.push_back({frequency, offset, slot->first.text});
    }
    tone_noise_ = false;
  }

  // Hint round (see kHeartbeatSnrCommand): the failed candidates once more,
  // on the audio as the passes left it, with the answered-station hints only.
  // No subtraction. A candidate found again in a later pass is tried once.
  if (!answered_hints_.empty() && !hint_spots.empty()) {
    prepare_baseband();
    answered_only_ = true;
    std::vector<std::pair<float, float>> tried;
    for (auto const& spot : hint_spots) {
      bool seen = false;
      for (auto const& earlier : tried) {
        if (std::abs(earlier.first - spot.first) < 0.5f &&
            std::abs(earlier.second - spot.second) < 0.01f) {
          seen = true;
          break;
        }
      }
      if (seen) continue;
      tried.push_back(spot);

      float frequency = spot.first;
      float offset = spot.second;
      int hard_errors = -1;
      float snr = 0.0f;
      int no_rescues = 0;
      auto frame = attempt_decode(data.params.syncStats, false, frequency, offset,
                                  hard_errors, snr, no_rescues, emit);
      if (!frame) continue;

      int const rounded_snr = static_cast<int>(std::round(snr));
      auto [slot, inserted] = decoded.try_emplace(std::move(*frame), rounded_snr);
      if (!inserted) continue;

      emit(events::Decoded{data.params.utc,
                           rounded_snr,
                           offset - Mode::start_seconds,
                           frequency,
                           slot->first.text,
                           slot->first.type,
                           1.0f - hard_errors / 60.0f,
                           Mode::event_mode});
      reported_.push_back({frequency, offset, slot->first.text});
    }
    answered_only_ = false;
  }

  // List round (see kListMaxShare): the failed candidates once more, on the
  // audio as the passes left it, scored against every likely heartbeat reply.
  // No subtraction. A candidate found again in a later pass is tried once.
  if (!answered_calls_.empty() && !list_spots.empty()) {
    list_frames_.clear();
    std::uint32_t const own = data.hint_own_call & 0x0FFFFFFFu;
    std::vector<std::uint32_t> heard;
    for (std::uint32_t call : data.hint_heard_calls) {
      call &= 0x0FFFFFFFu | kHintPortable;
      std::uint32_t const base = call & 0x0FFFFFFFu;
      if (base == 0 || base == own) continue;
      if (std::find_if(heard.begin(), heard.end(), [&](std::uint32_t earlier) {
            return (earlier & 0x0FFFFFFFu) == base;
          }) != heard.end()) {
        continue;
      }
      heard.push_back(call);
      if (heard.size() == kHintMaxHeard) break;
    }
    for (std::uint32_t const heard_call : heard) {
      std::uint32_t const from = heard_call & 0x0FFFFFFFu;
      int const from_portable = (heard_call & kHintPortable) != 0 ? 0x80 : 0;
      for (std::uint32_t to : answered_calls_) {
        if (to == from) continue;
        for (int number = 1; number <= 62; ++number) {
          // Directed frame (type 3), command HEARTBEAT SNR, the sender's
          // portable flag as heard, the answered station's clear, the SNR
          // number; first and last frame (type 3).
          std::uint64_t const value = (std::uint64_t{3} << 61) | (std::uint64_t{from} << 33) |
                                      (std::uint64_t{to} << 5) |
                                      static_cast<std::uint64_t>(kHeartbeatSnrCommand);
          std::string const text = protocol::varicode::pack72bits(
              value, static_cast<std::uint8_t>(from_portable | number));
          std::array<int, kChannelSymbols> tones{};
          legacy_encode(3, kCostas, text.c_str(), tones.data());
          std::array<float, kCodeLength> sign{};
          for (std::size_t k = 0; k < 29; ++k) {
            for (std::size_t b = 0; b < 3; ++b) {
              sign[3 * k + b] = ((tones[7 + k] >> (2 - b)) & 1) ? 1.0f : -1.0f;
              sign[87 + 3 * k + b] = ((tones[43 + k] >> (2 - b)) & 1) ? 1.0f : -1.0f;
            }
          }
          list_frames_.push_back(sign);
        }
      }
    }

    if (!list_frames_.empty()) {
      prepare_baseband();
      list_only_ = true;
      std::vector<std::pair<float, float>> tried;
      for (auto const& spot : list_spots) {
        bool seen = false;
        for (auto const& earlier : tried) {
          if (std::abs(earlier.first - spot.first) < 0.5f &&
              std::abs(earlier.second - spot.second) < 0.01f) {
            seen = true;
            break;
          }
        }
        if (seen) continue;
        tried.push_back(spot);

        float frequency = spot.first;
        float offset = spot.second;
        int hard_errors = -1;
        float snr = 0.0f;
        int no_rescues = 0;
        auto frame = attempt_decode(data.params.syncStats, false, frequency, offset,
                                    hard_errors, snr, no_rescues, emit);
        if (!frame) continue;

        int const rounded_snr = static_cast<int>(std::round(snr));
        auto [slot, inserted] = decoded.try_emplace(std::move(*frame), rounded_snr);
        if (!inserted) continue;

        emit(events::Decoded{data.params.utc,
                             rounded_snr,
                             offset - Mode::start_seconds,
                             frequency,
                             slot->first.text,
                             slot->first.type,
                             1.0f - hard_errors / 60.0f,
                             Mode::event_mode});
        reported_.push_back({frequency, offset, slot->first.text});
      }
      list_only_ = false;
    }
  }

  return decoded.size();
}

}  // namespace

std::size_t legacy_decode(DecodeState const& state,
                          std::function<void(events::Variant const&)> emit_fn) {
  static thread_local std::unique_ptr<ChannelDecoder<ProfileA>> decoder_a;
  static thread_local std::unique_ptr<ChannelDecoder<ProfileB>> decoder_b;
  static thread_local std::unique_ptr<ChannelDecoder<ProfileC>> decoder_c;
  static thread_local std::unique_ptr<ChannelDecoder<ProfileE>> decoder_e;
  static thread_local std::unique_ptr<ChannelDecoder<ProfileI>> decoder_i;

  auto emit = [&](events::Variant const& event) {
    if (emit_fn) emit_fn(event);
  };

  auto run = [&](auto& decoder, int position, int size) {
    using Decoder =
        typename std::remove_reference_t<decltype(decoder)>::element_type;
    if (!decoder) decoder = std::make_unique<Decoder>();
    return (*decoder)(state, position, size, emit);
  };

  int const submodes = state.params.nsubmodes;
  std::size_t total = 0;

  emit(events::DecodeStarted{submodes});

  if ((submodes & (1 << ProfileI::bit_index)) != 0) {
    total += run(decoder_i, state.params.kposI, state.params.kszI);
  }
  if ((submodes & (1 << ProfileE::bit_index)) != 0) {
    total += run(decoder_e, state.params.kposE, state.params.kszE);
  }
  if ((submodes & (1 << ProfileC::bit_index)) != 0) {
    total += run(decoder_c, state.params.kposC, state.params.kszC);
  }
  if ((submodes & (1 << ProfileB::bit_index)) != 0) {
    total += run(decoder_b, state.params.kposB, state.params.kszB);
  }
  if ((submodes & (1 << ProfileA::bit_index)) != 0) {
    total += run(decoder_a, state.params.kposA, state.params.kszA);
  }

  emit(events::DecodeFinished{total});
  return total;
}

void legacy_encode(int const type, protocol::CostasArray const& costas,
                   char const* const message, int* const tones) {
  std::array<std::uint8_t, 11> bytes{};

  for (int i = 0, j = 0; i < kFrameCharacters; i += 4, j += 3) {
    std::uint32_t const word = (static_cast<std::uint32_t>(decoder::word_for(message[i])) << 18) |
                               (static_cast<std::uint32_t>(decoder::word_for(message[i + 1])) << 12) |
                               (static_cast<std::uint32_t>(decoder::word_for(message[i + 2])) << 6) |
                               static_cast<std::uint32_t>(decoder::word_for(message[i + 3]));

    bytes[static_cast<std::size_t>(j)] = static_cast<std::uint8_t>(word >> 16);
    bytes[static_cast<std::size_t>(j + 1)] = static_cast<std::uint8_t>(word >> 8);
    bytes[static_cast<std::size_t>(j + 2)] = static_cast<std::uint8_t>(word);
  }

  for (int i = 0; i < kFrameCharacters; ++i) {
    if (decoder::word_for(message[i]) == 0xFF) {
      throw std::runtime_error("Invalid character in message");
    }
  }

  bytes[9] = static_cast<std::uint8_t>((type & 0x7) << 5);
  std::uint16_t const crc = decoder::crc12(bytes.data(), bytes.size());
  bytes[9] |= static_cast<std::uint8_t>((crc >> 7) & 0x1F);
  bytes[10] = static_cast<std::uint8_t>((crc & 0x7F) << 1);

  int* costas_out = tones;
  int* parity_out = tones + 7;
  int* data_out = tones + 43;

  for (auto const& array : costas) {
    std::copy(array.begin(), array.end(), costas_out);
    costas_out += 36;
  }

  std::size_t bit_count = 0;
  std::size_t byte_index = 0;
  std::uint8_t byte_mask = 0x80;
  std::uint8_t parity_word = 0;
  std::uint8_t data_word = 0;

  for (std::size_t i = 0; i < kPayloadBits; ++i) {
    bool parity = false;
    for (std::size_t j = 0; j < kPayloadBits; ++j) {
      bool const message_bit =
          (bytes[j / 8] & (1u << (7 - (j % 8)))) != 0;
      parity ^= decoder::parity_bit(i, j) && message_bit;
    }

    parity_word = static_cast<std::uint8_t>((parity_word << 1) | (parity ? 1u : 0u));
    data_word = static_cast<std::uint8_t>(
        (data_word << 1) | ((bytes[byte_index] & byte_mask) != 0 ? 1u : 0u));
    byte_mask = byte_mask == 1 ? (++byte_index, 0x80) : static_cast<std::uint8_t>(byte_mask >> 1);

    if (++bit_count == 3) {
      *parity_out++ = parity_word;
      *data_out++ = data_word;
      parity_word = 0;
      data_word = 0;
      bit_count = 0;
    }
  }
}

}  // namespace js8core
