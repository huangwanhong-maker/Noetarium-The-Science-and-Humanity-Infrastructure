// Checks of hermeneia::reasoner: capability-gated ReasonerRegistry (metric-free deductive adapter runs on non-metric
// poset space while metric Lipschitz adapter is refused on non-metric space and succeeds on opt-in metric space),
// plus cross-interpreter functorial comparison detecting mutual comparability, directional alignment, and full
// incommensurability!

#include <hermeneia/reasoner/framework.hpp>

#include <calx/verification/check.hpp>

#include <memory>

using namespace hermeneia;
using namespace hermeneia::reasoner;
using namespace hermeneia::spaces;
using kategoria::finite::Index;

int main() {
  calx::verification::Suite s;

  // Build non-metric poset semantic space: denied (0) -> permitted (1).
  const auto norm_cat = kategoria::finite::chain(2);
  SemanticSpace nonmetric_sp;
  nonmetric_sp.id = "nonmetric_norm_poset";
  nonmetric_sp.family = CarrierFamily::order_lattice;
  nonmetric_sp.category_spec.name = "NormPoset";
  nonmetric_sp.category_spec.category = norm_cat;
  const auto adm_nonmetric = admit_space(nonmetric_sp);

  // Build opt-in metric space.
  SemanticSpace metric_sp;
  metric_sp.id = "metric_embedding";
  metric_sp.family = CarrierFamily::metric_lipschitz;
  metric_sp.category_spec.name = "MetricSlice";
  metric_sp.category_spec.category = kategoria::finite::discrete({"z", "zhat"}, "M");
  metric_sp.category_spec.capabilities.metric_lipschitz = true;
  metric_sp.category_spec.metric = kategoria::spaces::MetricCarrier{"M", {"z", "zhat"}, {{0.0, 0.02}, {0.02, 0.0}}, 1e-12};
  const auto adm_metric = admit_space(metric_sp);

  ReasonerRegistry reg;
  reg.register_adapter(std::make_shared<DeductiveInterpretationAdapter>());
  reg.register_adapter(std::make_shared<LipschitzEnclosureAdapter>());

  // ---- 1. Metric-free deductive adapter runs cleanly on non-metric poset space -------------------------------------------
  {
    kernel::InterpretationPackage pkg;
    pkg.package_id = "pkg_park";
    pkg.space_id = adm_nonmetric.space.id;
    pkg.candidate_reading = "broad";
    pkg.retained_rivals = {"narrow"};
    pkg.provenance = {"panel", kernel::InterpreterKind::panel, "1.0", kernel::Grade::B, {}};
    pkg.formal_case_text =
        "engine classical\n"
        "open vehicle: broad | narrow\n"
        "formula [vehicle=broad] ∧ bicycle → prohibited\n"
        "formula bicycle\n"
        "query prohibited\n";

    const auto out = reg.run("deductive_interpretation", adm_nonmetric, pkg);
    s.require("deductive adapter runs on non-metric space and classifies open query as arguable with feedback",
              out.verdict.undecided() && out.standings.at("prohibited") == "arguable" && !out.feedback.empty());

    // Metric Lipschitz adapter MUST be cleanly refused by capability gate on the non-metric space!
    const auto refused = reg.run("lipschitz_enclosure", adm_nonmetric, pkg);
    s.require("capability gate refuses metric Lipschitz adapter on non-metric space",
              refused.verdict.fails() && !refused.feedback.empty());
  }

  // ---- 2. Opt-in metric Lipschitz adapter succeeds on metric space -------------------------------------------------------
  {
    kernel::InterpretationPackage mpkg;
    mpkg.package_id = "pkg_embed";
    mpkg.space_id = adm_metric.space.id;
    mpkg.candidate_reading = "dependency_high";
    mpkg.provenance = {"llm_probe", kernel::InterpreterKind::neural_llm, "v1", kernel::Grade::C, {}};
    mpkg.obligations.push_back({"obl_lip", "lipschitz", "threshold check",
                                {{"L", "2.0"}, {"eps", "0.02"}, {"a", "0.85"}, {"b", "0.90"}, {"threshold", "0.75"}}});

    const auto out = reg.run("lipschitz_enclosure", adm_metric, mpkg);
    s.require("Lipschitz adapter certifies f(z) > 0.75 on metric space (0.85 - 0.04 = 0.81 > 0.75)",
              out.verdict.holds() && out.standings.at("obl_lip") == "holds");
  }

  // ---- 3. Cross-interpreter functorial comparison: directional alignment & full incommensurability -----------------------
  {
    const auto pt = kategoria::finite::discrete({"provision"}, "SingleProvision");
    // In chain(2): obj 0 = denied, obj 1 = permitted; arrow 0 = id_0, 1 = id_1, 2 = (0 ≤ 1).
    const kategoria::functors::Functor F_restrict{"Restrictive", {0}, {0}};
    const kategoria::functors::Functor F_permit{"Permissive", {1}, {1}};

    const auto dir = compare_interpreters(pt, adm_nonmetric, F_restrict, F_permit);
    s.require("restrictive → permissive is directionally aligned (1 forward, 0 backward)",
              dir.classification == AlignmentClassification::directionally_aligned &&
              dir.nat_1_to_2 == 1 && dir.nat_2_to_1 == 0);

    // In discrete({"rock", "island"}): two rival functors mapping provision to rock vs island are INCOMMENSURABLE!
    SemanticSpace disc_sp;
    disc_sp.id = "discrete_status";
    disc_sp.category_spec.name = "Status";
    disc_sp.category_spec.category = kategoria::finite::discrete({"rock", "island"}, "Status");
    const auto adm_disc = admit_space(disc_sp);

    const kategoria::functors::Functor F_rock{"TribunalRock", {0}, {0}};
    const kategoria::functors::Functor F_island{"StateIsland", {1}, {1}};
    const auto inc = compare_interpreters(pt, adm_disc, F_rock, F_island);
    s.require("rival functors into distinct discrete objects are certified incommensurable with feedback",
              inc.classification == AlignmentClassification::incommensurable &&
              inc.nat_1_to_2 == 0 && inc.nat_2_to_1 == 0 && inc.verdict.fails() && !inc.feedback.empty());
  }

  return s.done();
}
