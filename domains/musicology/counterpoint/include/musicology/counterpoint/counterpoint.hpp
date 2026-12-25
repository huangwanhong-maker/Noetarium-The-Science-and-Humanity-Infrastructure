// Counterpoint: formal first-species counterpoint verification (Fux / Palestrina rules) and polyphonic voice-crossing
// braid extraction directly onto morphe::algebra::Braid (Dehornoy handle reduction, permutation, writhe, crossings).
// The domain's theory note, theory/harmony-rhythm-counterpoint.md, §3.
//
// Pure header-only C++20, zero I/O, standing solely on musicology::pitch, musicology::rhythm, and morphe::algebra.

#pragma once

#include <morphe/algebra/braid.hpp>
#include <musicology/pitch/pitch.hpp>
#include <musicology/rhythm/rhythm.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace musicology::counterpoint {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("musicology::counterpoint: ") + what);
}
}  // namespace detail

// ---- 1. Formal vertical interval and contrapuntal motion classification -----------------------------------------------------

enum class IntervalClass { PerfectConsonance, ImperfectConsonance, Dissonance };
enum class MotionKind { Static, Oblique, Contrary, Similar, Parallel };

// Classifies an unsigned semitone interval in 12-TET diatonic/chromatic counterpoint:
// Perfect consonances: P1 (0), P5 (7), P8 (0 mod 12).
// Imperfect consonances: m3 (3), M3 (4), m6 (8), M6 (9).
// Dissonances: m2 (1), M2 (2), P4 (5, treated as dissonant in two-voice first species), TT (6), m7 (10), M7 (11).
inline IntervalClass classify_vertical_interval(int semitones) noexcept {
  const int ic = std::abs(semitones) % 12;
  switch (ic) {
    case 0:
    case 7:
      return IntervalClass::PerfectConsonance;
    case 3:
    case 4:
    case 8:
    case 9:
      return IntervalClass::ImperfectConsonance;
    default:
      return IntervalClass::Dissonance;
  }
}

inline bool is_perfect_fifth(int semitones) noexcept { return std::abs(semitones) % 12 == 7; }
inline bool is_octave_or_unison(int semitones) noexcept { return std::abs(semitones) % 12 == 0; }

inline MotionKind classify_motion(int v1_prev, int v1_next, int v2_prev, int v2_next) noexcept {
  const int d1 = v1_next - v1_prev;
  const int d2 = v2_next - v2_prev;
  if (d1 == 0 && d2 == 0) return MotionKind::Static;
  if (d1 == 0 || d2 == 0) return MotionKind::Oblique;
  if ((d1 > 0 && d2 < 0) || (d1 < 0 && d2 > 0)) return MotionKind::Contrary;
  // Same direction: parallel if vertical interval class (modulo octave) is preserved, else similar.
  const int ic_prev = std::abs(v2_prev - v1_prev) % 12;
  const int ic_next = std::abs(v2_next - v1_next) % 12;
  return (ic_prev == ic_next) ? MotionKind::Parallel : MotionKind::Similar;
}

inline std::string motion_name(MotionKind m) {
  switch (m) {
    case MotionKind::Static:   return "static";
    case MotionKind::Oblique:  return "oblique";
    case MotionKind::Contrary: return "contrary";
    case MotionKind::Similar:  return "similar";
    case MotionKind::Parallel: return "parallel";
  }
  return "unknown";
}

// ---- 2. Strict first-species counterpoint verifier --------------------------------------------------------------------------

enum class RuleViolationKind {
  NonPerfectOpening,
  NonOctaveUnisonCadence,
  VerticalDissonance,
  ParallelFifth,
  ParallelOctaveOrUnison,
  HiddenPerfectConsonance,
  ForbiddenMelodicLeap,
  VoiceCrossing
};

struct RuleViolation {
  RuleViolationKind kind;
  std::size_t step = 0;  // 0-indexed measure/beat
  std::string message;
};

struct FirstSpeciesVerdict {
  bool strict_valid = true;                // true iff zero hard violations (voice crossing tracked separately if allowed)
  std::vector<RuleViolation> violations;
  std::vector<MotionKind> motions;
  std::size_t perfect_count = 0;
  std::size_t imperfect_count = 0;
  std::size_t dissonance_count = 0;
  double contrary_motion_ratio = 0.0;
  double stepwise_motion_ratio = 0.0;
  double imperfect_consonance_ratio = 0.0;
};

inline FirstSpeciesVerdict verify_first_species(const std::vector<int>& cantus_firmus,
                                                const std::vector<int>& counterpoint_line,
                                                bool forbid_voice_crossing = true) {
  detail::require(cantus_firmus.size() >= 2, "first-species counterpoint requires at least 2 notes");
  detail::require(cantus_firmus.size() == counterpoint_line.size(), "cantus firmus and counterpoint must have equal length");

  FirstSpeciesVerdict v;
  const std::size_t n = cantus_firmus.size();

  // Determine initial vertical orientation (whether counterpoint begins above or below cantus firmus).
  int initial_sign = 0;
  for (std::size_t i = 0; i < n; ++i) {
    if (counterpoint_line[i] != cantus_firmus[i]) {
      initial_sign = (counterpoint_line[i] > cantus_firmus[i]) ? 1 : -1;
      break;
    }
  }

  // Vertical intervals at every step.
  for (std::size_t i = 0; i < n; ++i) {
    const int diff = counterpoint_line[i] - cantus_firmus[i];
    const IntervalClass ic = classify_vertical_interval(diff);
    if (ic == IntervalClass::PerfectConsonance) ++v.perfect_count;
    else if (ic == IntervalClass::ImperfectConsonance) ++v.imperfect_count;
    else {
      ++v.dissonance_count;
      v.violations.push_back({RuleViolationKind::VerticalDissonance, i,
                              "vertical dissonance (" + std::to_string(std::abs(diff) % 12) + " semitones) at step " + std::to_string(i)});
    }
    if (forbid_voice_crossing && initial_sign != 0 && diff != 0 && ((diff > 0 ? 1 : -1) != initial_sign)) {
      v.violations.push_back({RuleViolationKind::VoiceCrossing, i,
                              "voice crossing at step " + std::to_string(i)});
    }
  }

  // Opening and cadential rules.
  if (classify_vertical_interval(counterpoint_line.front() - cantus_firmus.front()) != IntervalClass::PerfectConsonance) {
    v.violations.push_back({RuleViolationKind::NonPerfectOpening, 0, "opening interval must be a perfect consonance (P1, P5, or P8)"});
  }
  if (!is_octave_or_unison(counterpoint_line.back() - cantus_firmus.back())) {
    v.violations.push_back({RuleViolationKind::NonOctaveUnisonCadence, n - 1, "final cadence must close on unison or octave"});
  }

  // Step-to-step motion, parallel/hidden fifths & octaves, and melodic leap rules.
  std::size_t contrary = 0;
  std::size_t stepwise = 0;
  for (std::size_t i = 0; i + 1 < n; ++i) {
    const int cf0 = cantus_firmus[i], cf1 = cantus_firmus[i + 1];
    const int cp0 = counterpoint_line[i], cp1 = counterpoint_line[i + 1];
    const MotionKind mk = classify_motion(cf0, cf1, cp0, cp1);
    v.motions.push_back(mk);
    if (mk == MotionKind::Contrary) ++contrary;

    const int d_cf = std::abs(cf1 - cf0);
    const int d_cp = std::abs(cp1 - cp0);
    if (d_cp <= 2) ++stepwise;

    // Disallowed melodic leaps in strict species counterpoint (tritone=6, m7=10, M7=11, >octave, or M6=9 descending/ascending in strict Fux;
    // here we flag tritone, sevenths, and leaps > 12 semitones).
    auto bad_leap = [](int d) { return d == 6 || d == 10 || d == 11 || d > 12; };
    if (bad_leap(d_cp)) {
      v.violations.push_back({RuleViolationKind::ForbiddenMelodicLeap, i + 1,
                              "forbidden melodic leap of " + std::to_string(d_cp) + " semitones in counterpoint at step " + std::to_string(i + 1)});
    }
    if (bad_leap(d_cf)) {
      v.violations.push_back({RuleViolationKind::ForbiddenMelodicLeap, i + 1,
                              "forbidden melodic leap of " + std::to_string(d_cf) + " semitones in cantus firmus at step " + std::to_string(i + 1)});
    }

    const int iv0 = cp0 - cf0;
    const int iv1 = cp1 - cf1;
    const bool same_dir = ((cf1 - cf0) > 0 && (cp1 - cp0) > 0) || ((cf1 - cf0) < 0 && (cp1 - cp0) < 0);

    if (same_dir && is_perfect_fifth(iv0) && is_perfect_fifth(iv1)) {
      v.violations.push_back({RuleViolationKind::ParallelFifth, i + 1,
                              "parallel fifth between steps " + std::to_string(i) + " and " + std::to_string(i + 1)});
    }
    if (same_dir && is_octave_or_unison(iv0) && is_octave_or_unison(iv1)) {
      v.violations.push_back({RuleViolationKind::ParallelOctaveOrUnison, i + 1,
                              "parallel octave/unison between steps " + std::to_string(i) + " and " + std::to_string(i + 1)});
    }
    // Hidden (direct) fifth or octave: similar (non-parallel) motion into a perfect consonance when the upper voice leaps (> 2 semitones).
    if (mk == MotionKind::Similar && classify_vertical_interval(iv1) == IntervalClass::PerfectConsonance) {
      const int upper_leap = (cp1 >= cf1) ? d_cp : d_cf;
      if (upper_leap > 2) {
        v.violations.push_back({RuleViolationKind::HiddenPerfectConsonance, i + 1,
                                "hidden (direct) perfect consonance with upper-voice leap at step " + std::to_string(i + 1)});
      }
    }
  }

  v.contrary_motion_ratio = static_cast<double>(contrary) / static_cast<double>(n - 1);
  v.stepwise_motion_ratio = static_cast<double>(stepwise) / static_cast<double>(n - 1);
  v.imperfect_consonance_ratio = static_cast<double>(v.imperfect_count) / static_cast<double>(n);
  v.strict_valid = v.violations.empty();
  return v;
}

// ---- 3. Contrapuntal Voice-Crossing Braid Extraction onto morphe::algebra::Braid --------------------------------------------

struct ContrapuntalBraidReport {
  morphe::algebra::Braid braid;
  std::vector<int> reduced_word;
  bool reduction_finished = true;
  bool is_trivial = true;
  bool is_pure = true;
  long writhe = 0;                          // exponent sum
  std::vector<std::size_t> permutation;     // final rank of each starting strand
  std::vector<std::vector<long>> pair_crossings;
  std::size_t crossing_events = 0;
};

// Extracts the Artin braid word generated by voice crossings across m >= 2 simultaneous melodic lines of length T.
// Voices are ordered from lowest to highest pitch (ties broken deterministically by voice index). Whenever two adjacent
// ranked voices invert order between step t and step t+1, an elementary adjacent transposition is emitted in chronological
// crossing order (interpolated linearly by exact crossing fraction s in (0, 1)), with sign +i when the lower-indexed voice
// passes upward over the higher-indexed voice and -i otherwise, recording genuine contrapuntal chirality in B_m.
inline ContrapuntalBraidReport extract_voice_braid(const std::vector<std::vector<int>>& voices) {
  const std::size_t m = voices.size();
  detail::require(m >= 2, "voice braid extraction requires at least 2 voices");
  const std::size_t T = voices[0].size();
  detail::require(T >= 2, "voice braid extraction requires at least 2 time steps");
  for (std::size_t v = 1; v < m; ++v) detail::require(voices[v].size() == T, "all voices must have equal length");

  // Maintain current rank ordering of voice ids (lowest pitch at position 0, highest at position m-1).
  std::vector<std::size_t> order(m);
  std::iota(order.begin(), order.end(), std::size_t{0});
  std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
    if (voices[a][0] != voices[b][0]) return voices[a][0] < voices[b][0];
    return a < b;
  });

  std::vector<int> word;
  for (std::size_t t = 0; t + 1 < T; ++t) {
    // Desired order at t+1.
    std::vector<std::size_t> target = order;
    std::stable_sort(target.begin(), target.end(), [&](std::size_t a, std::size_t b) {
      if (voices[a][t + 1] != voices[b][t + 1]) return voices[a][t + 1] < voices[b][t + 1];
      return a < b;
    });

    // Map each voice to its target rank at t+1, and perform chronological adjacent swaps ordered by exact linear crossing time.
    std::vector<std::size_t> target_rank(m);
    for (std::size_t r = 0; r < m; ++r) target_rank[target[r]] = r;

    while (true) {
      // Find the adjacent inverted pair (pos, pos+1) with earliest crossing time s in [0, 1].
      std::optional<std::size_t> best_pos;
      double best_s = 2.0;
      for (std::size_t pos = 0; pos + 1 < m; ++pos) {
        const std::size_t va = order[pos];
        const std::size_t vb = order[pos + 1];
        if (target_rank[va] > target_rank[vb]) {
          const double d0 = static_cast<double>(voices[vb][t] - voices[va][t]);
          const double d1 = static_cast<double>(voices[va][t + 1] - voices[vb][t + 1]);
          const double denom = d0 + d1;
          const double s = (denom > 0.0) ? (d0 / denom) : 0.5;
          if (!best_pos || s < best_s - 1e-12) {
            best_pos = pos;
            best_s = s;
          }
        }
      }
      if (!best_pos) break;
      const std::size_t pos = *best_pos;
      const std::size_t va = order[pos];      // ascending through the crossing
      const std::size_t vb = order[pos + 1];  // descending through the crossing
      const int gen = static_cast<int>(pos + 1);
      const int sign = (va < vb) ? 1 : -1;    // chirality fixed by voice identity orientation
      word.push_back(sign * gen);
      std::swap(order[pos], order[pos + 1]);
    }
  }

  ContrapuntalBraidReport rep;
  rep.braid = morphe::algebra::Braid(m, word);
  rep.crossing_events = word.size();
  const auto red = morphe::algebra::handle_reduce(rep.braid.word);
  rep.reduced_word = red.word;
  rep.reduction_finished = red.finished;
  rep.is_trivial = red.finished && red.word.empty();
  rep.is_pure = morphe::algebra::pure(rep.braid);
  rep.writhe = morphe::algebra::exponent_sum(rep.braid);
  rep.permutation = morphe::algebra::permutation(rep.braid);
  rep.pair_crossings = morphe::algebra::crossings(rep.braid);
  return rep;
}

}  // namespace musicology::counterpoint
