#include "support.hpp"

namespace {
using namespace test;
void logits(Suite& s) {
  const Taste type{.5,12,6,3};
  const Menu menu{{30,12,20,1},{60,8,30,0},{45,11,30,0}};
  const auto p = evaluate(menu,type);
  s.check("two equal costs", p.log_probabilities[1] - p.log_probabilities[2], 1e-15);
  s.check("known odds", p.log_probabilities[0] - p.log_probabilities[1], 1e-15);
  s.check("inclusive value", p.surplus + 23 - 2*std::log(3.), 2e-14);
  auto more = menu;
  for (auto& x : more) x.fare += 3;
  const auto q = evaluate(more,type);
  for (std::size_t i = 0; i < 3; ++i)
    s.check("common surcharge probability", p.log_probabilities[i] - q.log_probabilities[i], 0);
  s.check("common surcharge welfare loss", p.surplus - q.surplus - 3., 1e-14);
  const auto rare = evaluate(Menu{{0,10000,0,0},{0,0,0,0}}, type);
  s.check("small alternative remains finite on log scale", rare.log_probabilities[0] + 5000, 0);
  s.check("large alternative stable", rare.log_probabilities[1], 0);
  rejects(s, "zero utility scale", [&] { evaluate(menu,{0,1,1,1}); });
  rejects(s, "invalid duration", [&] { evaluate(Menu{{-1,0,0,0}},type); });
  rejects(s, "invalid interchanges", [&] { evaluate(Menu{{2,1,1,missing}},type); });
  rejects(s, "no alternatives", [&] { evaluate({},type); });
}

void persistence(Suite& s) {
  // Opposing tastes give 0.8 and 0.2 for route zero.
  const Menu pair{{60,0,0,0},{0,std::log(4.),0,0}};
  const std::vector<Taste> grid{{1,0,0,0},{1,2*std::log(4.),0,0}};
  const Panel first{{pair,0},{pair,0}};
  auto f = forecast(first,grid,{.5,.5});
  s.check("panel probability", std::exp(f.log_evidence) - .34, 1e-14);
  s.require("redrawing at each task changes the likelihood", std::exp(f.log_evidence) > .25);
  s.check("first prediction", f.predictions[0][0] - .5, 1e-14);
  s.check("second prediction", f.predictions[1][0] - .68, 1e-14);
  s.check("posterior odds", f.posterior[0] - 16./17, 1e-14);
  s.check("Brier includes both alternatives", f.brier - .25 - .32*.32, 1e-14);
  const Panel mixed{{pair,0},{pair,1},{{pair[0]},0}};
  const Panel permuted{{pair,1},{{pair[0]},0},{pair,0}};
  auto h = histories(std::vector<Panel>{first,mixed},grid);
  for (std::size_t j = 0; j < grid.size(); ++j)
    s.check("one linear likelihood per person", std::exp(h(1,j)) - .16, 2e-14);
  const auto g = forecast(mixed,grid,{.3,.7});
  const auto q = forecast(permuted,grid,{.3,.7});
  s.check("choice order preserves joint likelihood", g.log_evidence - q.log_evidence, 1e-14);
  s.check("choice order preserves posterior", g.posterior[0] - q.posterior[0], 1e-14);
  const Panel sequence(1200,first.front());
  auto long_panel = forecast(sequence,grid,{.25,.75});
  s.check("long panels avoid product underflow",
          long_panel.log_evidence - std::log(.25) - 1200*std::log(.8), 1e-10);
  s.check("limiting posterior", long_panel.posterior[0] - 1, 1e-13);
  const Menu polarized{{60,0,0,0},{0,2000,0,0}};
  const std::vector<Taste> extreme{{1,0,0,0},{1,4000,0,0}};
  auto reversal = forecast(Panel{{polarized,0},{polarized,1}},extreme,{.5,.5});
  s.check("recovery after probability underflow", reversal.posterior[0] - .5, 1e-13);
  s.check("reversal log likelihood", reversal.log_evidence + 2000, 1e-12);
  rejects(s, "invalid chosen index", [&] { forecast(Panel{{pair,2}},grid,{.5,.5}); });
  rejects(s, "invalid simplex", [&] { forecast(first,grid,{.6,.5}); });
  rejects(s, "empty panel", [&] { panel_log_likelihood({},grid); });
  rejects(s, "empty grid", [&] { panel_log_likelihood(first,{}); });
}
} // namespace

int main() {
  test::Suite s;
  logits(s);
  persistence(s);
  return s.done();
}
