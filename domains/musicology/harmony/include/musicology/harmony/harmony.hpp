// Harmony: Plomp-Levelt / Sethares sensory roughness on arbitrary tunings, the Neo-Riemannian Tonnetz as a 2-complex on T^2
// with exact 5-limit comma holonomy lifts, and Tymoczko geometric voice-leading orbifolds T^n / S_n.
// The domain's theory note, theory/harmony-rhythm-counterpoint.md, §2.
//
// Pure header-only C++20, zero I/O, standing solely on musicology::pitch and musicology::tuning.

#pragma once

#include <musicology/pitch/pitch.hpp>
#include <musicology/tuning/tuning.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace musicology::harmony {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("musicology::harmony: ") + what);
}
inline int mod12(int x) noexcept {
  int r = x % 12;
  return r < 0 ? r + 12 : r;
}
}  // namespace detail

// ---- 1. Psychoacoustic sensory roughness (Plomp & Levelt 1965; Sethares 1993, 2005) ----------------------------------------

struct SpectralTone {
  double fundamental_hz = 261.6255653;
  // Pairs of (frequency_multiplier, amplitude)
  std::vector<std::pair<double, double>> partials;
};

// Ideal harmonic timbre with exponential spectral rolloff a_k = rolloff^(k-1), k = 1..n_partials.
inline SpectralTone harmonic_tone(double fundamental_hz, std::size_t n_partials = 6, double rolloff = 0.88) {
  detail::require(fundamental_hz > 0.0, "fundamental frequency must be positive");
  detail::require(n_partials >= 1, "tone must have at least one partial");
  detail::require(rolloff > 0.0 && rolloff <= 1.0, "rolloff must lie in (0, 1]");
  SpectralTone t;
  t.fundamental_hz = fundamental_hz;
  t.partials.reserve(n_partials);
  double amp = 1.0;
  for (std::size_t k = 1; k <= n_partials; ++k) {
    t.partials.emplace_back(static_cast<double>(k), amp);
    amp *= rolloff;
  }
  return t;
}

// Plomp-Levelt / Sethares (1993) sensory dissonance between two pure sinusoidal partials.
inline double partial_roughness(double f1, double a1, double f2, double a2) noexcept {
  if (f1 <= 0.0 || f2 <= 0.0 || a1 <= 0.0 || a2 <= 0.0) return 0.0;
  const double fmin = std::min(f1, f2);
  const double df = std::fabs(f2 - f1);
  if (df == 0.0) return 0.0;
  constexpr double dstar = 0.24;
  constexpr double s1 = 0.0207;
  constexpr double s2 = 18.96;
  constexpr double b1 = 3.5;
  constexpr double b2 = 5.75;
  const double s = dstar / (s1 * fmin + s2);
  const double val = std::min(a1, a2) * (std::exp(-b1 * s * df) - std::exp(-b2 * s * df));
  return val > 0.0 ? val : 0.0;
}

// Cross-tone sensory roughness of a chord (sums partial pairs across distinct tones; optionally includes intra-tone partials).
inline double chord_roughness(const std::vector<SpectralTone>& tones, bool include_self = false) {
  double total = 0.0;
  for (std::size_t i = 0; i < tones.size(); ++i) {
    if (include_self) {
      const auto& pi = tones[i].partials;
      for (std::size_t a = 0; a < pi.size(); ++a) {
        for (std::size_t b = a + 1; b < pi.size(); ++b) {
          total += partial_roughness(tones[i].fundamental_hz * pi[a].first, pi[a].second,
                                     tones[i].fundamental_hz * pi[b].first, pi[b].second);
        }
      }
    }
    for (std::size_t j = i + 1; j < tones.size(); ++j) {
      for (const auto& [r1, a1] : tones[i].partials) {
        for (const auto& [r2, a2] : tones[j].partials) {
          total += partial_roughness(tones[i].fundamental_hz * r1, a1,
                                     tones[j].fundamental_hz * r2, a2);
        }
      }
    }
  }
  return total;
}

inline double dyad_roughness_cents(double interval_cents, double ref_hz = 261.6255653,
                                   std::size_t n_partials = 6, double rolloff = 0.88) {
  const double f2 = ref_hz * pitch::ratio_from_cents(interval_cents);
  return chord_roughness({harmonic_tone(ref_hz, n_partials, rolloff), harmonic_tone(f2, n_partials, rolloff)}, false);
}

struct TuningRoughnessProfile {
  std::string tuning_name;
  std::vector<double> curve_cents;
  std::vector<double> curve_roughness;
  std::vector<std::string> degree_names;
  std::vector<double> degree_cents;
  std::vector<double> degree_roughness;
  double mean_fifth_roughness = 0.0;
  double mean_major_third_roughness = 0.0;
  double wolf_roughness = 0.0;
};

inline TuningRoughnessProfile tuning_roughness_profile(const tuning::Tuning& t, double ref_hz = 261.6255653,
                                                       std::size_t curve_samples = 241,
                                                       std::size_t n_partials = 6, double rolloff = 0.88) {
  detail::require(curve_samples >= 2, "curve_samples must be at least 2");
  TuningRoughnessProfile out;
  out.tuning_name = t.name;
  out.curve_cents.reserve(curve_samples);
  out.curve_roughness.reserve(curve_samples);
  for (std::size_t i = 0; i < curve_samples; ++i) {
    const double c = 1200.0 * static_cast<double>(i) / static_cast<double>(curve_samples - 1);
    out.curve_cents.push_back(c);
    out.curve_roughness.push_back(dyad_roughness_cents(c, ref_hz, n_partials, rolloff));
  }
  for (const auto& d : t.degrees) {
    out.degree_names.push_back(d.name);
    out.degree_cents.push_back(d.cents);
    out.degree_roughness.push_back(dyad_roughness_cents(d.cents, ref_hz, n_partials, rolloff));
  }
  const auto fs = tuning::fifths(t);
  if (!fs.empty()) {
    double s = 0.0;
    for (const auto& dy : fs) s += dyad_roughness_cents(dy.cents, ref_hz, n_partials, rolloff);
    out.mean_fifth_roughness = s / static_cast<double>(fs.size());
    out.wolf_roughness = dyad_roughness_cents(tuning::wolf(t).cents, ref_hz, n_partials, rolloff);
  }
  const auto m3s = tuning::major_thirds(t);
  if (!m3s.empty()) {
    double s = 0.0;
    for (const auto& dy : m3s) s += dyad_roughness_cents(dy.cents, ref_hz, n_partials, rolloff);
    out.mean_major_third_roughness = s / static_cast<double>(m3s.size());
  }
  return out;
}

// ---- 2. Neo-Riemannian Tonnetz 2-Complex & 5-Limit Comma Holonomy Lift ------------------------------------------------------

enum class TriadMode : int { Major = 0, Minor = 1 };

struct Triad {
  int root_pc = 0;  // 0 = C, 1 = C#, ..., 11 = B
  TriadMode mode = TriadMode::Major;

  std::array<int, 3> pitch_classes() const noexcept {
    const int r = detail::mod12(root_pc);
    return mode == TriadMode::Major
               ? std::array<int, 3>{r, detail::mod12(r + 4), detail::mod12(r + 7)}
               : std::array<int, 3>{r, detail::mod12(r + 3), detail::mod12(r + 7)};
  }

  std::string name() const {
    static const char* const names[12] = {"C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    return std::string(names[detail::mod12(root_pc)]) + (mode == TriadMode::Major ? " maj" : " min");
  }

  friend bool operator==(const Triad& a, const Triad& b) noexcept {
    return detail::mod12(a.root_pc) == detail::mod12(b.root_pc) && a.mode == b.mode;
  }
};

struct TonnetzTopology {
  int vertices = 12;          // 12 pitch classes
  int edges = 36;             // 12 fifths + 12 major thirds + 12 minor thirds
  int faces = 24;             // 12 major + 12 minor triads
  int euler_characteristic = 0;  // V - E + F = 0 (flat torus T^2)
  std::array<int, 3> betti = {1, 2, 1};
};

inline constexpr TonnetzTopology tonnetz_topology() noexcept { return TonnetzTopology{}; }

// Exact involutive Neo-Riemannian generators P, L, R (Cohn 1998; Tymoczko 2011).
inline Triad apply_P(Triad t) noexcept {
  return Triad{detail::mod12(t.root_pc), t.mode == TriadMode::Major ? TriadMode::Minor : TriadMode::Major};
}

inline Triad apply_L(Triad t) noexcept {
  return t.mode == TriadMode::Major ? Triad{detail::mod12(t.root_pc + 4), TriadMode::Minor}
                                    : Triad{detail::mod12(t.root_pc - 4), TriadMode::Major};
}

inline Triad apply_R(Triad t) noexcept {
  return t.mode == TriadMode::Major ? Triad{detail::mod12(t.root_pc - 3), TriadMode::Minor}
                                    : Triad{detail::mod12(t.root_pc + 3), TriadMode::Major};
}

// Composite Neo-Riemannian moves: Slide (S = LPR), Nebenverwandt (N = RLP), Hexatonic pole (H = LPL).
inline Triad apply_S(Triad t) noexcept { return apply_R(apply_P(apply_L(t))); }
inline Triad apply_N(Triad t) noexcept { return apply_P(apply_L(apply_R(t))); }
inline Triad apply_H(Triad t) noexcept { return apply_L(apply_P(apply_L(t))); }

inline Triad apply_op(Triad t, char op) {
  switch (op) {
    case 'P': case 'p': return apply_P(t);
    case 'L': case 'l': return apply_L(t);
    case 'R': case 'r': return apply_R(t);
    case 'S': case 's': return apply_S(t);
    case 'N': case 'n': return apply_N(t);
    case 'H': case 'h': return apply_H(t);
    default: detail::require(false, "unknown Neo-Riemannian operator (expected P, L, R, S, N, or H)");
  }
  return t;
}

inline Triad apply_word(Triad t, std::string_view word) {
  for (char c : word) {
    if (c == ' ' || c == '-' || c == ',') continue;
    t = apply_op(t, c);
  }
  return t;
}

// Exact 5-limit prime-exponent lattice coordinate (e2, e3, e5) representing exact frequency ratio 2^e2 * 3^e3 * 5^e5.
struct FiveLimitCoord {
  long long e2 = 0;
  long long e3 = 0;
  long long e5 = 0;

  FiveLimitCoord operator+(const FiveLimitCoord& o) const noexcept { return {e2 + o.e2, e3 + o.e3, e5 + o.e5}; }
  FiveLimitCoord operator-(const FiveLimitCoord& o) const noexcept { return {e2 - o.e2, e3 - o.e3, e5 - o.e5}; }
  friend bool operator==(const FiveLimitCoord&, const FiveLimitCoord&) = default;

  pitch::Ratio to_ratio() const {
    return pitch::stack(pitch::Ratio(2), e2) * pitch::stack(pitch::Ratio(3), e3) * pitch::stack(pitch::Ratio(5), e5);
  }
  double cents() const { return pitch::cents(to_ratio()); }
  // Octave-reduced representative in [1/sqrt(2), sqrt(2)) (signed deviation in [-600, +600) cents).
  double signed_comma_cents() const {
    double c = std::fmod(cents(), 1200.0);
    if (c >= 600.0) c -= 1200.0;
    if (c < -600.0) c += 1200.0;
    return c;
  }
  // Exact octave-reduced ratio in [1, 2).
  pitch::Ratio octave_reduced_ratio() const { return pitch::octave_reduce(to_ratio()); }
};

// Pure 5-limit intervals on the universal cover Z^3:
// P5 = 3/2 = (-1, 1, 0), M3 = 5/4 = (-2, 0, 1), m3 = 6/5 = (1, 1, -1).
inline constexpr FiveLimitCoord STEP_P5{-1, 1, 0};
inline constexpr FiveLimitCoord STEP_M3{-2, 0, 1};
inline constexpr FiveLimitCoord STEP_m3{1, 1, -1};

struct LiftedTriad {
  Triad triad;
  FiveLimitCoord root;

  // Exact 5-limit coordinates of the three voices (root, third, fifth).
  std::array<FiveLimitCoord, 3> tone_coords() const noexcept {
    if (triad.mode == TriadMode::Major) {
      return {root, root + STEP_M3, root + STEP_P5};
    }
    return {root, root + STEP_m3, root + STEP_P5};
  }
};

// Exact universal-cover lift of P, L, R preserving two exact 5-limit pitches at every flip.
inline LiftedTriad lift_P(const LiftedTriad& x) noexcept {
  return LiftedTriad{apply_P(x.triad), x.root};
}
inline LiftedTriad lift_L(const LiftedTriad& x) noexcept {
  const FiveLimitCoord next_root = (x.triad.mode == TriadMode::Major) ? (x.root + STEP_M3) : (x.root - STEP_M3);
  return LiftedTriad{apply_L(x.triad), next_root};
}
inline LiftedTriad lift_R(const LiftedTriad& x) noexcept {
  const FiveLimitCoord next_root = (x.triad.mode == TriadMode::Major) ? (x.root - STEP_m3) : (x.root + STEP_m3);
  return LiftedTriad{apply_R(x.triad), next_root};
}
inline LiftedTriad lift_op(const LiftedTriad& x, char op) {
  switch (op) {
    case 'P': case 'p': return lift_P(x);
    case 'L': case 'l': return lift_L(x);
    case 'R': case 'r': return lift_R(x);
    case 'S': case 's': return lift_R(lift_P(lift_L(x)));
    case 'N': case 'n': return lift_P(lift_L(lift_R(x)));
    case 'H': case 'h': return lift_L(lift_P(lift_L(x)));
    default: detail::require(false, "unknown Neo-Riemannian operator");
  }
  return x;
}

struct HolonomyReport {
  std::vector<LiftedTriad> path;
  bool closed_in_12tet = false;
  FiveLimitCoord net_shift;              // raw 5-limit exponent shift (e2, e3, e5)
  pitch::Ratio comma_ratio{1};           // octave-reduced exact comma ratio in [1, 2)
  double signed_drift_cents = 0.0;       // signed pitch drift in (-600, 600] cents
  double holonomy_phase_rad = 0.0;       // U(1) phase 2*pi * signed_drift_cents / 1200
  std::string comma_name;
};

inline std::string identify_comma(const pitch::Ratio& r) {
  if (r == pitch::unison()) return "exact unison (zero holonomy)";
  if (r == pitch::syntonic_comma() || r == pitch::octave_reduce(pitch::inverse(pitch::syntonic_comma())))
    return "syntonic comma (81/80)";
  if (r == pitch::pythagorean_comma() || r == pitch::octave_reduce(pitch::inverse(pitch::pythagorean_comma())))
    return "Pythagorean comma (531441/524288)";
  if (r == pitch::lesser_diesis() || r == pitch::octave_reduce(pitch::inverse(pitch::lesser_diesis())))
    return "lesser diesis (128/125)";
  if (r == pitch::greater_diesis() || r == pitch::octave_reduce(pitch::inverse(pitch::greater_diesis())))
    return "greater diesis (648/625)";
  if (r == pitch::schisma() || r == pitch::octave_reduce(pitch::inverse(pitch::schisma())))
    return "schisma (32805/32768)";
  if (r == pitch::diaschisma() || r == pitch::octave_reduce(pitch::inverse(pitch::diaschisma())))
    return "diaschisma (2048/2025)";
  return "compound 5-limit comma (" + r.str() + ")";
}

inline HolonomyReport tonnetz_holonomy(Triad start, std::string_view word) {
  HolonomyReport rep;
  LiftedTriad cur{start, FiveLimitCoord{0, 0, 0}};
  rep.path.push_back(cur);
  for (char c : word) {
    if (c == ' ' || c == '-' || c == ',') continue;
    cur = lift_op(cur, c);
    rep.path.push_back(cur);
  }
  rep.closed_in_12tet = (cur.triad == start);
  rep.net_shift = cur.root;
  rep.comma_ratio = cur.root.octave_reduced_ratio();
  rep.signed_drift_cents = cur.root.signed_comma_cents();
  rep.holonomy_phase_rad = 2.0 * std::numbers::pi * rep.signed_drift_cents / 1200.0;
  rep.comma_name = identify_comma(rep.comma_ratio);
  return rep;
}

// ---- 3. Tymoczko Geometric Voice-Leading Orbifold T^n / S_n (Tymoczko 2006, 2011) ------------------------------------------

struct VoiceLeadingResult {
  std::vector<std::size_t> assignment;  // voice i of chord A moves to voice assignment[i] of chord B
  std::vector<double> shifts_cents;     // signed shortest circular shift in [-period/2, period/2]
  double l1_cents = 0.0;
  double l2_cents = 0.0;
  double linf_cents = 0.0;
  double contrary_fraction = 0.0;       // share of voice pairs moving in strictly opposite directions
};

inline double circular_signed_diff(double a, double b, double period = 1200.0) noexcept {
  double d = std::fmod(b - a, period);
  if (d > 0.5 * period) d -= period;
  if (d <= -0.5 * period) d += period;
  return d;
}

// Exact minimal-distance bijective voice leading on the orbifold T^n / S_n (for 1 <= n <= 8).
// Minimizes L1 taxicab norm (with L2 tie-break), matching Tymoczko's minimal voice-leading metric.
inline VoiceLeadingResult optimal_voice_leading(const std::vector<double>& chord_a_cents,
                                                const std::vector<double>& chord_b_cents,
                                                double period = 1200.0) {
  const std::size_t n = chord_a_cents.size();
  detail::require(n >= 1 && n == chord_b_cents.size(), "chords must be non-empty and have equal voice count");
  detail::require(n <= 8, "exact orbifold permutation search supports up to 8 voices");
  detail::require(period > 0.0, "octave period must be positive");

  std::vector<std::size_t> perm(n);
  std::iota(perm.begin(), perm.end(), std::size_t{0});

  bool have_best = false;
  VoiceLeadingResult best;
  do {
    std::vector<double> shifts(n);
    double l1 = 0.0, l2_sq = 0.0, linf = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      const double d = circular_signed_diff(chord_a_cents[i], chord_b_cents[perm[i]], period);
      shifts[i] = d;
      const double ad = std::fabs(d);
      l1 += ad;
      l2_sq += d * d;
      if (ad > linf) linf = ad;
    }
    const double l2 = std::sqrt(l2_sq);
    if (!have_best || l1 < best.l1_cents - 1e-12 || (std::fabs(l1 - best.l1_cents) <= 1e-12 && l2 < best.l2_cents - 1e-12)) {
      have_best = true;
      best.assignment = perm;
      best.shifts_cents = std::move(shifts);
      best.l1_cents = l1;
      best.l2_cents = l2;
      best.linf_cents = linf;
    }
  } while (std::next_permutation(perm.begin(), perm.end()));

  // Compute contrary-motion fraction among distinct moving voice pairs.
  std::size_t moving_pairs = 0;
  std::size_t contrary_pairs = 0;
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = i + 1; j < n; ++j) {
      if (std::fabs(best.shifts_cents[i]) > 1e-9 && std::fabs(best.shifts_cents[j]) > 1e-9) {
        ++moving_pairs;
        if (best.shifts_cents[i] * best.shifts_cents[j] < 0.0) ++contrary_pairs;
      }
    }
  }
  best.contrary_fraction = moving_pairs > 0 ? static_cast<double>(contrary_pairs) / static_cast<double>(moving_pairs) : 0.0;
  return best;
}

inline std::vector<double> triad_cents_12tet(Triad t) {
  const auto pcs = t.pitch_classes();
  return {100.0 * pcs[0], 100.0 * pcs[1], 100.0 * pcs[2]};
}

}  // namespace musicology::harmony
