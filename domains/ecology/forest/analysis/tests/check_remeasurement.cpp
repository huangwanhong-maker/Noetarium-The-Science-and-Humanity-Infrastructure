#include <ecology/forest/remeasurement.hpp>
#include "common.hpp"

#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

namespace {
using namespace ecology::forest;

TaggedTree stem(std::string id, double d, Event event = Event::unclassified) {
  return {id, Tree{Taxon{"S", "G", "F"}, d}, event};
}

Scheme example() {
  Scheme s;
  Group g;
  g.aboveground = Power{0, 2, 1};
  g.roots = Ratio{std::log(.25), 0};
  g.d_min = 8;
  g.d_max = 25;
  s.fallback = s.add(g);
  s.carbon_fraction = .4;
  return s;
}

PlotStock components(const Remeasurement& r) {
  auto v = r.survivor_growth;
  v += r.ingrowth;
  v += r.planted;
  v += r.other_entries;
  return v - r.deaths - r.removals - r.below_limit - r.other_exits;
}

void census_example(Suite& s) {
  std::vector<TaggedTree> before{stem("A", 10),
                                 stem("B", 20),
                                 stem("C", 30, Event::died),
                                 stem("D", 12, Event::removed),
                                 stem("E", 5, Event::below_limit),
                                 stem("F", 15)};
  std::vector<TaggedTree> after{stem("B", 19), stem("G", 6, Event::ingrowth), stem("A", 14), stem("H", 8, Event::planted),
                                stem("I", 7)};
  const auto model = example();
  const auto r = remeasure(before, after, model, .25, 4, 5);
  // 100+400+900+144+25+225 -> 361+36+196+64+49
  s.check("opening dry mass above ground", r.opening.aboveground_kg - 1794, 1e-11);
  s.check("closing basal area", r.closing.basal_m2 - 706 * std::numbers::pi / 40000, 1e-15);
  s.check("opening dry mass roots", r.opening.root_kg - 448.5, 1e-11);
  s.check("survivor growth includes decreases", r.survivor_growth.aboveground_kg - 57, 1e-12);
  s.check("death at opening DBH", r.deaths.aboveground_kg - 900, 1e-11);
  s.check("harvest at opening DBH", r.removals.aboveground_kg - 144, 1e-12);
  s.check("below limit", r.below_limit.aboveground_kg - 25, 1e-12);
  s.check("unresolved exit", r.other_exits.aboveground_kg - 225, 1e-12);
  s.check("ingrowth", r.ingrowth.aboveground_kg - 36, 1e-12);
  s.check("planting", r.planted.aboveground_kg - 64, 1e-12);
  s.check("unresolved entry", r.other_entries.aboveground_kg - 49, 1e-12);
  s.check("net live carbon change per ha per year", r.change_per_ha_year.carbon_kg + 544, 1e-11);
  s.check("net stem change per ha per year", r.change_per_ha_year.stems + 1, 0);
  s.check("stem increment per year", r.mean_dbh_increment_cm_year - .375, 0);
  s.check("interval death lower bound", r.death_fraction_min - 1. / 6, 0);
  s.check("interval death upper bound", r.death_fraction_max - 1. / 3, 0);
  s.require("tag and model audit",
            r.matched == 2 && r.decreasing_dbh == 1 && r.outside_range == 4 && r.fallback == 11 && !r.without_root_model);
  s.check("attribute balance", components(r).carbon_kg - (r.closing.carbon_kg - r.opening.carbon_kg), 1e-12);
  std::vector<Tree> opening;
  for (auto& row : before)
    opening.push_back(row.tree);
  s.check("cross-check existing urban forest inventory", r.opening.carbon_kg - stock(opening, model).carbon, 1e-12);

  auto capped = model;
  capped.cap_beyond_range = true;
  capped.groups[0].roots.reset();
  const auto loss = remeasure(before, {}, capped, 1, 1, 5);
  s.check("range cap", loss.deaths.aboveground_kg - 625, 1e-12);
  s.require("root model audit", loss.without_root_model == 6 && !loss.opening.root_kg);
  s.require("no observed survivors", std::isnan(loss.mean_dbh_increment_cm_year));
  const auto empty = remeasure({}, {}, model, 1, 1, 5);
  s.require("empty plots are sampling units", !empty.closing.stems && !empty.opening.carbon_kg &&
                                                  std::isnan(empty.death_fraction_min) &&
                                                  std::isnan(empty.death_fraction_max));

  std::mt19937 gen(42);
  std::uniform_real_distribution<double> diameter(5, 70);
  double max_mass_error = 0, max_rate_error = 0;
  for (int trial = 0; trial < 100; ++trial) {
    for (auto& row : before)
      row.tree.dbh = diameter(gen);
    for (auto& row : after)
      row.tree.dbh = diameter(gen);
    std::shuffle(before.begin(), before.end(), gen);
    std::shuffle(after.begin(), after.end(), gen);
    const auto t = remeasure(before, after, model, .4, 5, 5);
    const auto net = components(t);
    max_mass_error =
        std::max(max_mass_error, std::abs(net.aboveground_kg + t.opening.aboveground_kg - t.closing.aboveground_kg));
    max_rate_error = std::max(max_rate_error, std::abs(t.change_per_ha_year.carbon_kg - net.carbon_kg / 2));
  }
  s.check("shuffled component closure", max_mass_error, 1e-11);
  s.check("unit scaling property", max_rate_error, 1e-11);
}

void validate(Suite& s) {
  std::vector<TaggedTree> before{stem("X", 10)}, after{stem("X", 15)};
  auto model = example();
  const auto run = [&](double area = 1, double years = 1, double min = 5) {
    return remeasure(before, after, model, area, years, min);
  };
  s.require("positive area", rejects([&] { run(0); }));
  s.require("positive years", rejects([&] { run(1, -1); }));
  s.require("finite duration", rejects([&] { run(1, NAN); }));
  s.require("eligible stems only", rejects([&] { run(1, 1, 11); }));
  s.require("finite cutoff", rejects([&] { run(1, 1, NAN); }));
  before.push_back(before.front());
  s.require("unique per visit", rejects([&] { run(); }));
  before.pop_back();
  after[0].tag.clear();
  s.require("stable tags", rejects([&] { run(); }));
  after[0] = stem("X", 15, Event::died);
  s.require("survivor classification", rejects([&] { run(); }));
  after[0].tag = "Y";
  s.require("exit label on entry", rejects([&] { run(); }));
  after[0].event = Event::planted;
  before[0].event = Event::ingrowth;
  s.require("entry label on exit", rejects([&] { run(); }));
  before[0] = stem("X", 10);
  after[0] = stem("X", 15);
  after[0].tree.taxon.species = "Other";
  s.require("tag reuse", rejects([&] { run(); }));
  after[0].tree.taxon.species = "";
  model.by_species["S"] = model.add(model.groups[0]);
  s.require("stop allometry drift", rejects([&] { run(); }));
  model.by_species["S"] = 5;
  s.require("bad model index", rejects([&] { run(); }));
  model = example();
  model.groups[0].aboveground.reset();
  s.require("incomplete mass model", rejects([&] { run(); }));
  model = example();
  model.carbon_fraction = 1.5;
  s.require("invalid carbon fraction", rejects([&] { run(); }));
  model = example();
  after[0].tree.dbh = NAN;
  s.require("missing DBH", rejects([&] { run(); }));
  after[0].tree.dbh = 1e250;
  s.require("implausible stock overflow", rejects([&] { run(); }));
}
} // namespace
int main() {
  Suite s;
  census_example(s);
  validate(s);
  return s.done();
}
