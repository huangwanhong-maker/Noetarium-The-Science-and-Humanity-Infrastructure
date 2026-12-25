// Checks of rhythm (rhythm.hpp): Euclidean rhythms, necklace canonicalization, maximal evenness theorem, exact rational
// polyrhythmic phase lattices, syncopation, and cross-cultural rhythm presets.

#include <musicology/rhythm/rhythm.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace mr = musicology::rhythm;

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
}  // namespace

int main() {
  calx::verification::Suite s;

  // ---- Euclidean canonical timelines
  const auto tres = mr::tresillo();
  s.require("Tresillo E(3,8) has pattern x..x..x.", tres.pattern_string() == "x..x..x.", tres.pattern_string());
  s.require("Tresillo IOIs are [3, 3, 2]", mr::inter_onset_intervals(tres) == std::vector<std::size_t>{3, 3, 2});

  const auto cinq = mr::cinquillo();
  s.require("Cinquillo E(5,8) has pattern x.xx.xx.", cinq.pattern_string() == "x.xx.xx.", cinq.pattern_string());

  const auto bembe = mr::bembe_12();
  s.require("West African Bembé E(7,12) has 7 onsets on 12 steps", bembe.steps() == 12 && bembe.pulse_count() == 7);
  s.require("Bembé IOIs sum to 12 and contain only steps 1 and 2", [&]() {
    const auto iois = mr::inter_onset_intervals(bembe);
    std::size_t sum = 0;
    for (auto d : iois) {
      sum += d;
      if (d != 1 && d != 2) return false;
    }
    return sum == 12;
  }());

  // ---- Complement duality: complement of E(k, n) lies in the same necklace as E(n - k, n)
  {
    bool all_dual = true;
    for (std::size_t n = 3; n <= 16; ++n) {
      for (std::size_t k = 1; k < n; ++k) {
        if (!mr::same_necklace(mr::complement(mr::euclidean(k, n)), mr::euclidean(n - k, n))) {
          all_dual = false;
        }
      }
    }
    s.require("complement of E(k, n) is cyclically equivalent to E(n - k, n) for all 3 <= n <= 16", all_dual);
  }

  // ---- Rotation invariance of chord distance sum and IOI entropy
  {
    const auto e513 = mr::euclidean(5, 13);
    double max_cd_diff = 0.0, max_ent_diff = 0.0;
    const double cd0 = mr::chord_distance_sum(e513);
    const double ent0 = mr::ioi_entropy(e513);
    for (long long r = 1; r < 13; ++r) {
      const auto rot = mr::rotate(e513, r);
      max_cd_diff = std::max(max_cd_diff, std::fabs(mr::chord_distance_sum(rot) - cd0));
      max_ent_diff = std::max(max_ent_diff, std::fabs(mr::ioi_entropy(rot) - ent0));
    }
    s.check("chord distance sum is rotation-invariant on E(5,13)", max_cd_diff, 1e-12);
    s.check("IOI entropy is rotation-invariant on E(5,13)", max_ent_diff, 1e-12);
  }

  // ---- Maximal evenness theorem: exhaustive search over all (12 choose 5) = 792 binary rhythms
  {
    const double euc_max = mr::chord_distance_sum(mr::euclidean(5, 12));
    double global_max = 0.0;
    std::vector<bool> mask(12, false);
    std::fill(mask.end() - 5, mask.end(), true);
    do {
      mr::Cycle c{"test", mask};
      global_max = std::max(global_max, mr::chord_distance_sum(c));
    } while (std::next_permutation(mask.begin(), mask.end()));
    s.check("E(5,12) attains global maximum chord distance sum across all 792 5-of-12 rhythms", euc_max - global_max, 1e-12);
    s.check("evenness_ratio of E(5,12) is 1.0", mr::evenness_ratio(mr::euclidean(5, 12)) - 1.0, 1e-12);
    const auto clumped = mr::from_pattern("clumped", "xxxxx.......");
    s.require("clumped rhythm has strictly lower evenness ratio than Euclidean", mr::evenness_ratio(clumped) < 0.75);
  }

  // ---- Syncopation: isochronous downbeats have zero syncopation; Tresillo & Son Clave have positive syncopation
  {
    const auto iso = mr::from_pattern("four-on-floor", "x...x...x...x...");
    s.require("isochronous 4/4 beats have zero LHL syncopation and zero IOI entropy",
              mr::syncopation_lhl(iso) == 0 && std::fabs(mr::ioi_entropy(iso)) < 1e-12);
    s.require("Tresillo has positive syncopation", mr::syncopation_lhl(tres) > 0);
    s.require("Son Clave has positive syncopation", mr::syncopation_lhl(mr::son_clave()) > 0);
    s.require("Rupak Tala (3+2+2) has 3 onsets on 7 steps and positive IOI entropy",
              mr::rupak_tala().steps() == 7 && mr::rupak_tala().pulse_count() == 3 && mr::ioi_entropy(mr::rupak_tala()) > 0.9);
  }

  // ---- Exact rational polyrhythms: 3 against 4 (1 beat each) and 3:4:5 exact coincidences
  {
    const auto p34 = mr::analyze_polyrhythm({mr::euclidean(3, 3), mr::euclidean(4, 4)});
    s.require("3-against-4 polyrhythm has exact cycle duration 1, 6 distinct events, 1 coincidence at t=0",
              p34.cycle_duration == mr::Duration(1) && p34.total_events == 6 && p34.coincidence_count == 1 &&
                  p34.events.front().time == mr::Duration(0));

    // 3/2 beat cycle against 4/3 beat cycle: exact LCM is lcm(3,4)/gcd(2,3) = 12/1 = 12 beats!
    const auto p_irr = mr::analyze_polyrhythm(
        {mr::euclidean(1, 1), mr::euclidean(1, 1)},
        {mr::Duration(3) / mr::Duration(2), mr::Duration(4) / mr::Duration(3)});
    s.require("rational cycle durations 3/2 and 4/3 have exact LCM duration 12",
              p_irr.cycle_duration == mr::Duration(12) && p_irr.coincidence_count == 1);
  }

  // ---- Refusals
  s.require("euclidean refuses k > n and n == 0",
            refuses([]() { mr::euclidean(5, 4); }) && refuses([]() { mr::euclidean(0, 0); }));
  s.require("from_pattern refuses empty or invalid characters",
            refuses([]() { mr::from_pattern("e", ""); }) && refuses([]() { mr::from_pattern("bad", "x?x"); }));

  return s.done();
}
