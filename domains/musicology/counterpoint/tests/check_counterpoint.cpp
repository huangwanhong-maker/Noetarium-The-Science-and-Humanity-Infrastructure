// Checks of counterpoint (counterpoint.hpp): formal first-species counterpoint verification (Fux / Palestrina rules),
// transposition invariance, contrary-motion exclusion of parallels, and voice-crossing Artin braid extraction onto
// morphe::algebra::Braid with Dehornoy handle reduction.

#include <musicology/counterpoint/counterpoint.hpp>

#include <calx/verification/check.hpp>

#include <vector>

namespace mc = musicology::counterpoint;

int main() {
  calx::verification::Suite s;

  // ---- 1. Interval and motion classification
  s.require("P1, P5, P8 are perfect consonances",
            mc::classify_vertical_interval(0) == mc::IntervalClass::PerfectConsonance &&
                mc::classify_vertical_interval(7) == mc::IntervalClass::PerfectConsonance &&
                mc::classify_vertical_interval(12) == mc::IntervalClass::PerfectConsonance &&
                mc::classify_vertical_interval(19) == mc::IntervalClass::PerfectConsonance);
  s.require("m3, M3, m6, M6 are imperfect consonances",
            mc::classify_vertical_interval(3) == mc::IntervalClass::ImperfectConsonance &&
                mc::classify_vertical_interval(4) == mc::IntervalClass::ImperfectConsonance &&
                mc::classify_vertical_interval(8) == mc::IntervalClass::ImperfectConsonance &&
                mc::classify_vertical_interval(9) == mc::IntervalClass::ImperfectConsonance);
  s.require("m2, M2, P4, TT, m7, M7 are dissonances in two-voice first species",
            mc::classify_vertical_interval(1) == mc::IntervalClass::Dissonance &&
                mc::classify_vertical_interval(2) == mc::IntervalClass::Dissonance &&
                mc::classify_vertical_interval(5) == mc::IntervalClass::Dissonance &&
                mc::classify_vertical_interval(6) == mc::IntervalClass::Dissonance &&
                mc::classify_vertical_interval(10) == mc::IntervalClass::Dissonance &&
                mc::classify_vertical_interval(11) == mc::IntervalClass::Dissonance);

  // ---- 2. Classical Fux Gradus ad Parnassum Dorian Cantus Firmus & Valid First-Species Counterpoint above
  // CF:  D4  F4  E4  D4  G4  F4  A4  G4  F4  E4  D4   (MIDI: 62, 65, 64, 62, 67, 65, 69, 67, 65, 64, 62)
  // CP:  A4  A4  G4  A4  B4  C5  C5  B4  D5  C#5 D5   (MIDI: 69, 69, 67, 69, 71, 72, 72, 71, 74, 73, 74)
  // Wait: let's verify intervals:
  // 0: 69-62=7(P5)
  // 1: 69-65=4(M3), oblique
  // 2: 67-64=3(m3), similar/parallel m3? 4->3 similar
  // 3: 69-62=7(P5), contrary (cf 64->62 down, cp 67->69 up)
  // 4: 71-67=4(M3), similar into M3
  // 5: 72-65=7(P5), contrary (cf 67->65 down, cp 71->72 up)
  // 6: 72-69=3(m3), oblique
  // 7: 71-67=4(M3), similar into M3
  // 8: 74-65=9(M6), contrary (cf 67->65 down, cp 71->74 up)
  // 9: 73-64=9(M6), parallel M6 (allowed!)
  // 10: 74-62=12(P8), contrary (cf 64->62 down, cp 73->74 up)
  const std::vector<int> fux_cf = {62, 65, 64, 62, 67, 65, 69, 67, 65, 64, 62};
  const std::vector<int> fux_cp = {69, 69, 67, 69, 71, 72, 72, 71, 74, 73, 74};
  const auto ok = mc::verify_first_species(fux_cf, fux_cp);
  s.require("Fux-style first-species counterpoint passes all strict rules with zero violations",
            ok.strict_valid && ok.violations.empty() && ok.dissonance_count == 0);
  s.require("Fux example has strong contrary motion (>= 40%) and imperfect consonances (>= 50%)",
            ok.contrary_motion_ratio >= 0.4 && ok.imperfect_consonance_ratio >= 0.5);

  // Transposition invariance of formal counterpoint validity
  {
    std::vector<int> cf_t = fux_cf, cp_t = fux_cp;
    for (int& x : cf_t) x += 5;
    for (int& x : cp_t) x += 5;
    const auto ok_t = mc::verify_first_species(cf_t, cp_t);
    s.require("strict counterpoint verdict is invariant under chromatic transposition",
              ok_t.strict_valid == ok.strict_valid && ok_t.motions == ok.motions);
  }

  // ---- 3. Targeted violation detection
  {
    // Parallel fifths: (C4,G4) -> (D4,A4) -> (C4,C5)
    const auto pf = mc::verify_first_species({60, 62, 60}, {67, 69, 72});
    bool saw_pf = false;
    for (const auto& v : pf.violations)
      if (v.kind == mc::RuleViolationKind::ParallelFifth && v.step == 1) saw_pf = true;
    s.require("detects parallel fifth at exact step", !pf.strict_valid && saw_pf);

    // Parallel octaves: (C4,C5) -> (D4,D5) -> (C4,C5)
    const auto po = mc::verify_first_species({60, 62, 60}, {72, 74, 72});
    bool saw_po = false;
    for (const auto& v : po.violations)
      if (v.kind == mc::RuleViolationKind::ParallelOctaveOrUnison && v.step == 1) saw_po = true;
    s.require("detects parallel octave at exact step", !po.strict_valid && saw_po);

    // Hidden fifth: CF C4->D4 (+2), CP E4->A4 (+5 leap) into P5 (62, 69)
    const auto hf = mc::verify_first_species({60, 62, 60}, {64, 69, 72});
    bool saw_hf = false;
    for (const auto& v : hf.violations)
      if (v.kind == mc::RuleViolationKind::HiddenPerfectConsonance && v.step == 1) saw_hf = true;
    s.require("detects hidden fifth with upper-voice leap", !hf.strict_valid && saw_hf);

    // Vertical dissonance (tritone at step 1)
    const auto diss = mc::verify_first_species({60, 62, 60}, {67, 68, 72});
    bool saw_d = false;
    for (const auto& v : diss.violations)
      if (v.kind == mc::RuleViolationKind::VerticalDissonance && v.step == 1) saw_d = true;
    s.require("detects vertical dissonance (tritone)", !diss.strict_valid && saw_d);
  }

  // ---- 4. Contrapuntal Voice-Crossing Braid Extraction onto morphe::algebra::Braid
  {
    // Non-crossing voices produce trivial braid on 3 strands
    const auto non_cross = mc::extract_voice_braid({
        {48, 50, 52, 48},
        {60, 62, 60, 60},
        {72, 71, 72, 72},
    });
    s.require("non-crossing 3-voice polyphony induces trivial pure braid",
              non_cross.is_trivial && non_cross.is_pure && non_cross.crossing_events == 0 && non_cross.writhe == 0);

    // Single crossing of two voices: voice 0 climbs above voice 1 (word = [ +1 ], non-trivial, permutation [1, 0])
    const auto single = mc::extract_voice_braid({
        {60, 67},
        {64, 62},
    });
    s.require("single two-voice crossing induces non-trivial generator s1 and swaps strands",
              !single.is_trivial && !single.is_pure && single.crossing_events == 1 && single.writhe == 1 &&
                  single.permutation == std::vector<std::size_t>{1, 0});

    // Crossing then uncrossing by the inverse chirality cancels under Dehornoy handle reduction!
    // Step 0->1: v0 (60->68) rises over v1 (64->62) => +1.
    // Step 1->2: v1 (62->68) rises over v0 (68->60) => -1 (since v1 > v0).
    // Product s1 * s1^-1 reduces to trivial!
    const auto cancel = mc::extract_voice_braid({
        {60, 68, 60},
        {64, 62, 68},
    });
    s.require("crossing followed by opposite-chirality uncrossing reduces to trivial pure braid",
              cancel.crossing_events == 2 && cancel.is_trivial && cancel.is_pure && cancel.writhe == 0);

    // 3-voice Yang-Baxter / cyclic permutation braid:
    // t=0: v0=60, v1=64, v2=67 (order [0,1,2])
    // t=1: v0=65, v1=62, v2=68 (order [1,0,2]) => swap(0,1): +1
    // t=2: v0=70, v1=62, v2=66 (order [1,2,0]) => swap(0,2): +2
    // t=3: v0=70, v1=68, v2=64 (order [2,1,0]) => swap(1,2): +1
    // Word: s1 s2 s1 (positive half-twist Delta_3 in B_3, non-trivial, writhe = +3, permutation [2,1,0]!)
    const auto half_twist = mc::extract_voice_braid({
        {60, 65, 70, 70},
        {64, 62, 62, 68},
        {67, 68, 66, 64},
    });
    s.require("3-voice full inversion induces positive half-twist Delta_3 = s1 s2 s1 (writhe +3, reversal permutation)",
              !half_twist.is_trivial && half_twist.writhe == 3 &&
                  half_twist.braid.word == std::vector<int>{1, 2, 1} &&
                  half_twist.permutation == std::vector<std::size_t>{2, 1, 0});
  }

  return s.done();
}
