// Checks of philosophy::values (vaf.hpp): Bench-Capon (2003) Value-Based Argumentation Frameworks on apodeixis.
// Verifies audience defeat pruning, partial value orders, cyclic preference refusal, objective vs. subjective acceptance,
// value-reversal verdict flips on aesthetic and ethical disputes, and cross-audience Jaccard agreement.

#include <philosophy/values/vaf.hpp>

#include <calx/verification/check.hpp>

#include <vector>

namespace pv = philosophy::values;

namespace {
template <class F>
bool refuses(F&& f) {
  try {
    f();
  } catch (const std::exception&) {
    return true;
  }
  return false;
}
bool contains(const std::vector<std::size_t>& xs, std::size_t x) {
  for (std::size_t v : xs)
    if (v == x) return true;
  return false;
}
}  // namespace

int main() {
  calx::verification::Suite s;

  // ---- 1. Classic aesthetic/tuning dispute as a Bench-Capon VAF:
  // Values: 0 = Harmonic Purity (pure 5/4 thirds), 1 = Universal Modulation (closing the 12-fifth circle),
  //         2 = Epistemic Honesty (exposing comma holonomy explicitly).
  // Arguments:
  //   0 (Meantone): "Adopt quarter-comma meantone for pure 5/4 major thirds" [value 0]
  //   1 (EqualTemp): "Adopt 12-EDO so all 24 keys modulate without a wolf fifth" [value 1]
  //   2 (Holonomy): "Report exact 5-limit comma holonomy regardless of tuning choice" [value 2]
  // Attacks: 0 <-> 1 (mutual attack between meantone and 12-EDO); 2 is unattacked (objective!)
  pv::ValueFramework vf;
  vf.arg_count = 3;
  vf.arg_names = {"Meantone", "EqualTemp", "Holonomy"};
  vf.value_names = {"HarmonicPurity", "UniversalModulation", "EpistemicHonesty"};
  vf.arg_value = {0, 1, 2};
  vf.attacks = {{0, 1}, {1, 0}};

  // Audience A prefers HarmonicPurity > UniversalModulation > EpistemicHonesty => Meantone wins!
  const auto aud_purity = pv::Audience::from_ranking("Purity-first", 3, {0, 1, 2});
  const auto v_purity = pv::evaluate_audience(vf, aud_purity);
  s.require("Purity-first audience accepts Meantone and Holonomy, rejects EqualTemp",
            contains(v_purity.grounded.extension, 0) && !contains(v_purity.grounded.extension, 1) && contains(v_purity.grounded.extension, 2) &&
                v_purity.blocked_attacks.size() == 1 && v_purity.successful_attacks.size() == 1);

  // Audience B prefers UniversalModulation > HarmonicPurity => EqualTemp wins!
  const auto aud_mod = pv::Audience::from_ranking("Modulation-first", 3, {1, 0, 2});
  const auto v_mod = pv::evaluate_audience(vf, aud_mod);
  s.require("Modulation-first audience flips verdict: accepts EqualTemp and Holonomy, rejects Meantone",
            !contains(v_mod.grounded.extension, 0) && contains(v_mod.grounded.extension, 1) && contains(v_mod.grounded.extension, 2));

  // Partial audience where HarmonicPurity and UniversalModulation are declared INCOMPARABLE => both stay undecided in grounded!
  pv::Audience aud_partial;
  aud_partial.name = "Pluralist-partial";
  aud_partial.value_count = 3;
  aud_partial.strict_prefs = {{2, 0}};  // only compares EpistemicHonesty > HarmonicPurity
  const auto v_partial = pv::evaluate_audience(vf, aud_partial);
  s.require("partial audience leaves incomparable Meantone/EqualTemp undecided in grounded, with two preferred extensions",
            !contains(v_partial.grounded.extension, 0) && !contains(v_partial.grounded.extension, 1) && contains(v_partial.grounded.extension, 2) &&
                v_partial.preferred.sets.size() == 2);

  // Exhaustive enumeration across all 3! = 6 linear audiences:
  // Holonomy (2) is objectively acceptable (100%); Meantone (0) and EqualTemp (1) are subjectively acceptable (50% each).
  const auto univ = pv::analyze_all_audiences(vf);
  s.require("exhaustive enumeration over 3! = 6 audiences identifies Holonomy as objective, Meantone & EqualTemp as subjective",
            univ.total_linear_audiences == 6 && univ.objectively_acceptable == std::vector<std::size_t>{2} &&
                univ.subjectively_acceptable == std::vector<std::size_t>{0, 1, 2});
  s.check("Meantone acceptance fraction is 0.5", univ.acceptance_fraction[0] - 0.5, 1e-12);
  s.check("EqualTemp acceptance fraction is 0.5", univ.acceptance_fraction[1] - 0.5, 1e-12);
  s.check("Holonomy objective acceptance fraction is 1.0", univ.acceptance_fraction[2] - 1.0, 1e-12);

  // Cross-audience Jaccard agreement: Purity-first {0,2} vs Modulation-first {1,2} => 1/3
  s.check("Jaccard agreement between Purity-first and Modulation-first is 1/3",
          pv::audience_jaccard(v_purity, v_mod) - (1.0 / 3.0), 1e-12);

  // ---- 2. Chained reinstatement under value promotion (Bench-Capon classical 3-argument chain A -> B -> C)
  {
    pv::ValueFramework chain;
    chain.arg_count = 3;
    chain.value_names = {"V_A", "V_B", "V_C"};
    chain.arg_value = {0, 1, 2};
    chain.attacks = {{0, 1}, {1, 2}};  // A attacks B, B attacks C

    // If V_B > V_A, A's attack on B fails, so B survives and defeats C (if V_B >= V_C)
    const auto aud1 = pv::Audience::from_ranking("B>A>C", 3, {1, 0, 2});
    const auto r1 = pv::evaluate_audience(chain, aud1);
    s.require("when V_B > V_A > V_C, A fails to defeat B, so B defeats C and C is out",
              contains(r1.grounded.extension, 0) && contains(r1.grounded.extension, 1) && !contains(r1.grounded.extension, 2));

    // If V_A > V_B > V_C, A defeats B, reinstating C!
    const auto aud2 = pv::Audience::from_ranking("A>B>C", 3, {0, 1, 2});
    const auto r2 = pv::evaluate_audience(chain, aud2);
    s.require("when V_A > V_B > V_C, A defeats B and reinstates C",
              contains(r2.grounded.extension, 0) && !contains(r2.grounded.extension, 1) && contains(r2.grounded.extension, 2));
  }

  // ---- 3. Refusals: cyclic audience preferences must be refused
  {
    pv::Audience cyc{"cyclic", 3, {{0, 1}, {1, 2}, {2, 0}}};
    s.require("cyclic audience is detected as inconsistent and refused",
              !cyc.is_consistent() && refuses([&]() { pv::evaluate_audience(vf, cyc); }));
  }

  return s.done();
}
