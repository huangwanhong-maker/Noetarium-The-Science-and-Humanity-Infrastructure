// Checks of harmony (harmony.hpp): Plomp-Levelt / Sethares sensory roughness across historical tunings, Neo-Riemannian
// Tonnetz 2-complex topology and PLR group relations, exact 5-limit comma holonomy lifts (Lesser Diesis, Greater Diesis,
// Syntonic Comma, Pythagorean Comma), and Tymoczko geometric voice-leading orbifolds T^n / S_n.

#include <musicology/harmony/harmony.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <vector>

namespace mp = musicology::pitch;
namespace mt = musicology::tuning;
namespace mh = musicology::harmony;

int main() {
  calx::verification::Suite s;

  // ---- 1. Psychoacoustic sensory roughness (Plomp-Levelt / Sethares)
  {
    const double r_sine_unison = mh::dyad_roughness_cents(0.0, 261.6255653, 1);
    const double r_unison      = mh::dyad_roughness_cents(0.0, 261.6255653, 6);
    const double r_self        = mh::chord_roughness({mh::harmonic_tone(261.6255653, 6)}, true);
    const double r_m2          = mh::dyad_roughness_cents(100.0);
    const double r_p5          = mh::dyad_roughness_cents(mp::cents(mp::fifth()));
    const double r_p8          = mh::dyad_roughness_cents(1200.0);
    const double r_m3_ji       = mh::dyad_roughness_cents(mp::cents(mp::major_third()));
    const double r_m3_py       = mh::dyad_roughness_cents(mp::cents(mp::ditone()));
    s.check("pure-sine unison roughness is identically zero", r_sine_unison, 1e-15);
    s.check("multi-partial unison cross-roughness equals twice intrinsic single-tone self-roughness", r_unison - 2.0 * r_self, 1e-15);
    s.require("minor second is much rougher than pure fifth, octave, and unison", r_m2 > 5.0 * r_p5 && r_m2 > 5.0 * r_p8 && r_m2 > 10.0 * r_unison);
    s.require("pure 5/4 major third is smoother than Pythagorean 81/64 ditone", r_m3_ji < r_m3_py);

    // Quarter-comma meantone has pure 5/4 thirds (low roughness) but a howling wolf fifth (high roughness)
    const auto qcm = mt::meantone(mp::Ratio(1) / mp::Ratio(4));
    const auto et12 = mt::equal(12);
    const auto prof_qcm = mh::tuning_roughness_profile(qcm, 261.6255653, 121);
    const auto prof_et  = mh::tuning_roughness_profile(et12, 261.6255653, 121);
    s.require("quarter-comma meantone wolf fifth is much rougher than 12-EDO fifth",
              prof_qcm.wolf_roughness > prof_et.mean_fifth_roughness * 1.5);
    s.require("roughness profile matches sample count and degree count",
              prof_qcm.curve_cents.size() == 121 && prof_qcm.degree_roughness.size() == 12);
  }

  // ---- 2. Neo-Riemannian Tonnetz 2-Complex Topology and PLR Group Algebra
  {
    const auto top = mh::tonnetz_topology();
    s.require("Tonnetz torus has V=12, E=36, F=24, chi=0, Betti=(1,2,1)",
              top.vertices == 12 && top.edges == 36 && top.faces == 24 &&
                  (top.vertices - top.edges + top.faces) == top.euler_characteristic &&
                  top.euler_characteristic == 0 && top.betti == std::array<int, 3>{1, 2, 1});

    bool involutions_ok = true;
    bool cycles_ok = true;
    for (int pc = 0; pc < 12; ++pc) {
      for (int m = 0; m < 2; ++m) {
        const mh::Triad t{pc, m == 0 ? mh::TriadMode::Major : mh::TriadMode::Minor};
        if (!(mh::apply_P(mh::apply_P(t)) == t)) involutions_ok = false;
        if (!(mh::apply_L(mh::apply_L(t)) == t)) involutions_ok = false;
        if (!(mh::apply_R(mh::apply_R(t)) == t)) involutions_ok = false;
        if (!(mh::apply_word(t, "PLPLPL") == t)) cycles_ok = false;
        if (!(mh::apply_word(t, "PRPRPRPR") == t)) cycles_ok = false;
        if (!(mh::apply_word(t, "LRLRLRLRLRLRLRLRLRLRLRLR") == t)) cycles_ok = false;
      }
    }
    s.require("P, L, R are exact involutions on all 24 triads", involutions_ok);
    s.require("(PL)^3, (PR)^4, and (LR)^12 close identically on all 24 triads", cycles_ok);

    // Concrete classical check: C maj --P--> C min --L--> Ab maj --P--> Ab min --L--> E maj --P--> E min --L--> C maj
    const mh::Triad Cmaj{0, mh::TriadMode::Major};
    s.require("P(C maj) = C min, L(C maj) = E min, R(C maj) = A min",
              mh::apply_P(Cmaj) == mh::Triad{0, mh::TriadMode::Minor} &&
                  mh::apply_L(Cmaj) == mh::Triad{4, mh::TriadMode::Minor} &&
                  mh::apply_R(Cmaj) == mh::Triad{9, mh::TriadMode::Minor});
    s.require("Hexatonic pole H(C maj) = Ab min", mh::apply_H(Cmaj) == mh::Triad{8, mh::TriadMode::Minor});
  }

  // ---- 3. Exact 5-Limit Universal-Cover Comma Holonomy Theorems
  {
    const mh::Triad Cmaj{0, mh::TriadMode::Major};

    // Theorem A: Hexatonic cycle (PL)^3 closes in 12-TET with exact Lesser Diesis (128/125) holonomy!
    const auto hex = mh::tonnetz_holonomy(Cmaj, "PLPLPL");
    s.require("(PL)^3 closes in 12-TET with exact Lesser Diesis 128/125 holonomy",
              hex.closed_in_12tet && hex.comma_ratio == mp::lesser_diesis());
    s.check("(PL)^3 signed drift equals +41.059 cents (Lesser Diesis)",
            hex.signed_drift_cents - mp::cents(mp::lesser_diesis()), 1e-11, "cents");

    // Theorem B: Octatonic cycle (PR)^4 closes in 12-TET with exact Greater Diesis (648/625) holonomy!
    const auto oct = mh::tonnetz_holonomy(Cmaj, "PRPRPRPR");
    s.require("(PR)^4 closes in 12-TET with exact Greater Diesis 648/625 holonomy",
              oct.closed_in_12tet && oct.comma_ratio == mp::greater_diesis());
    s.check("(PR)^4 signed drift equals +62.565 cents (Greater Diesis)",
            oct.signed_drift_cents - mp::cents(mp::greater_diesis()), 1e-11, "cents");

    // Theorem C: Syntonic comma cycle (LR)^4 P L closes in 12-TET with exact Syntonic Comma (81/80) holonomy!
    const auto syn = mh::tonnetz_holonomy(Cmaj, "LRLRLRLRPL");
    s.require("(LR)^4 P L closes in 12-TET with exact Syntonic Comma 81/80 holonomy",
              syn.closed_in_12tet && syn.comma_ratio == mp::syntonic_comma());
    s.check("(LR)^4 P L signed drift equals +21.506 cents (Syntonic Comma)",
            syn.signed_drift_cents - mp::cents(mp::syntonic_comma()), 1e-11, "cents");

    // Theorem D: Full circle of fifths (LR)^12 closes in 12-TET with exact Pythagorean Comma (531441/524288) holonomy!
    const auto pyth = mh::tonnetz_holonomy(Cmaj, "LRLRLRLRLRLRLRLRLRLRLRLR");
    s.require("(LR)^12 closes in 12-TET with exact Pythagorean Comma 531441/524288 holonomy",
              pyth.closed_in_12tet && pyth.comma_ratio == mp::pythagorean_comma());
    s.check("(LR)^12 signed drift equals +23.460 cents (Pythagorean Comma)",
            pyth.signed_drift_cents - mp::cents(mp::pythagorean_comma()), 1e-11, "cents");

    // Theorem E: Universal-cover involutions P^2, L^2, R^2 have zero holonomy (exact unison 1/1)
    const auto triv = mh::tonnetz_holonomy(Cmaj, "PP LL RR");
    s.require("PP LL RR has exact zero holonomy (unison 1/1)",
              triv.closed_in_12tet && triv.comma_ratio == mp::unison() && triv.net_shift == mh::FiveLimitCoord{0, 0, 0});

    // Theorem F: Every single P, L, or R move preserves EXACTLY two 5-limit pitches on the universal cover!
    bool two_common_exact = true;
    const mh::LiftedTriad start{Cmaj, {0, 0, 0}};
    for (char op : {'P', 'L', 'R'}) {
      const auto a = start.tone_coords();
      const auto b = mh::lift_op(start, op).tone_coords();
      int common = 0;
      for (const auto& x : a)
        for (const auto& y : b)
          if (x == y) ++common;
      if (common != 2) two_common_exact = false;
    }
    s.require("each P, L, R universal-cover lift preserves exactly 2 exact 5-limit pitches", two_common_exact);
  }

  // ---- 4. Tymoczko Geometric Voice-Leading Orbifold T^n / S_n
  {
    const mh::Triad Cmaj{0, mh::TriadMode::Major};
    // P: C maj -> C min shifts 1 voice by 1 semitone (100 cents)
    const auto vl_P = mh::optimal_voice_leading(mh::triad_cents_12tet(Cmaj), mh::triad_cents_12tet(mh::apply_P(Cmaj)));
    s.check("P voice leading L1 distance is 100 cents", vl_P.l1_cents - 100.0, 1e-12, "cents");

    // L: C maj -> E min shifts C -> B by -100 cents (1 semitone)
    const auto vl_L = mh::optimal_voice_leading(mh::triad_cents_12tet(Cmaj), mh::triad_cents_12tet(mh::apply_L(Cmaj)));
    s.check("L voice leading L1 distance is 100 cents", vl_L.l1_cents - 100.0, 1e-12, "cents");

    // R: C maj -> A min shifts G -> A by +200 cents (2 semitones)
    const auto vl_R = mh::optimal_voice_leading(mh::triad_cents_12tet(Cmaj), mh::triad_cents_12tet(mh::apply_R(Cmaj)));
    s.check("R voice leading L1 distance is 200 cents", vl_R.l1_cents - 200.0, 1e-12, "cents");

    // H (Hexatonic pole C maj -> Ab min): {0,4,7} -> {8,11,3} = {-1, -1, +1} semitones => L1 = 300 cents, pure contrary pairs!
    const auto vl_H = mh::optimal_voice_leading(mh::triad_cents_12tet(Cmaj), mh::triad_cents_12tet(mh::apply_H(Cmaj)));
    s.check("Hexatonic pole H voice leading L1 distance is 300 cents", vl_H.l1_cents - 300.0, 1e-12, "cents");
    s.check("Hexatonic pole has 2/3 contrary moving pairs", vl_H.contrary_fraction - (2.0 / 3.0), 1e-12);

    // Symmetry of orbifold metric: d(A, B) == d(B, A)
    const auto vl_rev = mh::optimal_voice_leading(mh::triad_cents_12tet(mh::apply_H(Cmaj)), mh::triad_cents_12tet(Cmaj));
    s.check("orbifold L1 distance is symmetric", vl_H.l1_cents - vl_rev.l1_cents, 1e-12, "cents");
    s.check("orbifold L2 distance is symmetric", vl_H.l2_cents - vl_rev.l2_cents, 1e-12, "cents");
  }

  return s.done();
}
