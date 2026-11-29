// Checks of hermeneia::spaces: categorical admission of non-metric spaces (order-enriched poset, Grothendieck site,
// relational space), refusal of ill-formed spaces, open dynamical interpreter interface, and opt-in Lipschitz enclosure
// certification (and refusal on non-metric spaces).

#include <hermeneia/spaces/space.hpp>

#include <calx/verification/check.hpp>

using namespace hermeneia::spaces;
using kategoria::finite::Index;

int main() {
  calx::verification::Suite s;

  // ---- 1. Non-metric Pos-enriched semantic space admitted cleanly --------------------------------------------------------
  {
    const auto C = kategoria::finite::assemble(
        "NormOrder", {"denied", "permitted"},
        {{"id_d", 0, 0}, {"id_p", 1, 1}, {"lift", 0, 1}},
        {0, 1},
        [](Index g, Index f) -> Index { return g <= 1 ? f : g; });
    kategoria::spaces::HomOrder ord;
    ord.antisymmetric_required = true;
    ord.leq = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};

    SemanticSpace sp;
    sp.id = "nonmetric_poset";
    sp.family = CarrierFamily::order_lattice;
    sp.category_spec.name = "NormOrder";
    sp.category_spec.category = C;
    sp.category_spec.capabilities.order_enriched = true;
    sp.category_spec.hom_order = ord;

    const auto adm = admit_space(sp);
    s.require("non-metric Pos-enriched space is admitted with metric=no",
              adm.admitted && adm.admission_verdict.holds() && !adm.space.is_metric() &&
              adm.admission_verdict.piece("metric") == "no");

    // Attempting metric Lipschitz certification on a non-metric space MUST be refused cleanly.
    const auto lip_refused = certify_lipschitz_enclosure(adm, 1.0, 0.01, 0.9, 1.0, 0.5);
    s.require("Lipschitz certificate cleanly refused on non-metric space", lip_refused.verdict.fails());
  }

  // ---- 2. Open dynamical / LLM interpreter space (non-metric relational transition + adapter) ----------------------------
  {
    SemanticSpace sp;
    sp.id = "open_interp";
    sp.family = CarrierFamily::open_dynamical;
    sp.category_spec.name = "DiscreteSemantic";
    sp.category_spec.category = kategoria::finite::discrete({"voluntary", "coerced"}, "SemCat");
    sp.category_spec.capabilities.relational = true;
    sp.category_spec.capabilities.open_dynamical = true;
    sp.open_system = OpenSystemSpec{
        "CoupledInterp",
        {"z0", "z1"},          // internal states
        {"doc", "threat_ev"},  // inputs
        {"obs_ok", "obs_warn"},// observations
        {"voluntary", "coerced"},
        {{{0}, {1}}, {{1}, {1}}},  // Δ: threat_ev shifts z0 -> z1
        {{0}, {0, 1}},             // Ω: z0 observes obs_ok; z1 observes both
        {{0}, {1}},                // A: obs_ok -> voluntary; obs_warn -> coerced
    };
    const auto adm = admit_space(sp);
    s.require("non-metric open dynamical interpreter space admitted cleanly",
              adm.admitted && adm.space.open_system->proposals_from(1).size() == 2);
  }

  // ---- 3. Opt-in metric/Lipschitz space + exact enclosure certificate (Eq. 4) --------------------------------------------
  {
    SemanticSpace sp;
    sp.id = "embedding_metric";
    sp.family = CarrierFamily::metric_lipschitz;
    sp.category_spec.name = "MetricSlice";
    sp.category_spec.category = kategoria::finite::discrete({"z", "zhat"}, "M");
    sp.category_spec.capabilities.metric_lipschitz = true;
    sp.category_spec.metric = kategoria::spaces::MetricCarrier{"M", {"z", "zhat"}, {{0.0, 0.05}, {0.05, 0.0}}, 1e-12};

    const auto adm = admit_space(sp);
    s.require("opt-in metric/Lipschitz space admitted with metric=yes",
              adm.admitted && adm.space.is_metric() && adm.admission_verdict.piece("metric") == "yes");

    // L = 2.0, eps = 0.05 => L*eps = 0.10; [a, b] = [0.80, 0.90] => [0.70, 1.00].
    const auto ok = certify_lipschitz_enclosure(adm, 2.0, 0.05, 0.80, 0.90, 0.65);
    s.require("Lipschitz enclosure [0.70, 1.00] certifies f(z) > 0.65",
              ok.verdict.holds() && ok.exceeds_threshold && std::abs(ok.lower_bound - 0.70) < 1e-12);

    const auto straddle = certify_lipschitz_enclosure(adm, 2.0, 0.05, 0.80, 0.90, 0.75);
    s.require("straddling enclosure [0.70, 1.00] returns undecided for threshold 0.75",
              straddle.verdict.undecided() && !straddle.exceeds_threshold);

    const auto below = certify_lipschitz_enclosure(adm, 2.0, 0.05, 0.80, 0.90, 1.05);
    s.require("enclosure strictly below threshold 1.05 returns fails", below.verdict.fails());
  }

  // ---- 4. Ill-formed category refused by admission gate ------------------------------------------------------------------
  {
    SemanticSpace bad;
    bad.id = "bad_cat";
    bad.category_spec.name = "Broken";
    bad.category_spec.category.objects = {"A"};
    bad.category_spec.category.arrows = {{"id", 0, 0}};
    bad.category_spec.category.identity = {0};
    bad.category_spec.category.table = {};  // wrong table size!
    const auto adm = admit_space(bad);
    s.require("ill-formed semantic space category refused at admission gate", !adm.admitted && adm.admission_verdict.fails());
  }

  return s.done();
}
