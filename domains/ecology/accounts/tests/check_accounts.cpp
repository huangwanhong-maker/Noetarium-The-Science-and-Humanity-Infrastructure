#include <ecology/accounts/physical.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <map>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace {
using namespace ecology::accounts;
using calx::verification::Suite;

template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}

// The same partial-cell boundary at both dates. The final cell lies outside.
const Grid a{4, 3, 100, {1, 1, 1, 1, 2, 2, -1, 2, -1, 3, 1, 2}};
const Grid b{4, 3, 100, {1, 1, 1, 2, 1, 2, 1, -1, -1, 1, 3, 1}};
const std::array area{.8, .4, 1., .2, .6, 1., .9, .3, .8, .1, .45, 0.};

void changes(Suite& s) {
  const auto x = extent(a, b, area);
  const std::array types{-1, 1, 2, 3};
  // Independent weighted cross-tabulation, see accounts_reference.py.
  const double expected[4][4] = {{.8, .9, 0, 0}, {0, 2.2, .2, .45}, {.3, .6, 1, 0}, {0, .1, 0, 0}};
  double residual = 0;
  for (int i = 0; i < 4; ++i)
    for (int j = 0; j < 4; ++j) {
      auto it = x.transitions_ha.find({types[i], types[j]});
      residual += std::abs(expected[i][j] - (it == x.transitions_ha.end() ? 0 : it->second));
    }
  s.check("NumPy area matrix", residual, 1e-14);
  s.check("common mapped area", x.common_ha - 4.55, 1e-14);
  s.check("conversions", x.converted_ha - 1.35, 1e-14);
  s.check("area per unweighted cell", extent(a, b).total_ha - 12, 0);
  s.check("opening missing", x.unmapped_opening_ha - 1.7, 1e-14);
  s.check("closing missing", x.unmapped_closing_ha - 1.1, 1e-14);
  s.check("gain of known area", x.by_type.at(1).newly_mapped_ha - .9, 1e-15);
  s.check("loss of known area", x.by_type.at(2).lost_mapping_ha - .3, 1e-15);
  s.require("unknown is not a mapped type", !x.by_type.contains(-1));
  double opening = 0, closing = 0, gains = 0, losses = 0;
  for (const auto& [type, row] : x.by_type) {
    s.check("type balance",
            row.opening_ha + row.expansion_ha - row.contraction_ha + row.newly_mapped_ha - row.lost_mapping_ha -
                row.closing_ha,
            1e-14);
    s.check("persistent plus outflows", row.persistent_ha + row.contraction_ha + row.lost_mapping_ha - row.opening_ha,
            1e-14);
    opening += row.opening_ha;
    closing += row.closing_ha;
    gains += row.expansion_ha;
    losses += row.contraction_ha;
  }
  s.check("conserve accounting area", opening + x.unmapped_opening_ha - x.total_ha, 1e-14);
  s.check("conserve accounting area at close", closing + x.unmapped_closing_ha - x.total_ha, 1e-14);
  s.check("conversions cancel", gains - losses, 1e-14);
  auto invalid = b;
  invalid.cell = 200;
  s.require("reject inconsistent cell sizes", rejects([&] { extent(a, invalid); }));
  invalid = b;
  invalid.cover.back() = -2;
  s.require("validate missing class code", rejects([&] { extent(a, invalid); }));
  auto areas = area;
  areas[4] = -1;
  s.require("reject negative areas", rejects([&] { extent(a, b, areas); }));
  s.require("area raster shape", rejects([&] { extent(a, b, std::array{.5}); }));
}

void condition_changes(Suite& s) {
  const Indicator canopy{"canopy",
                         "fraction",
                         {{1, {0, .8}}, {2, {0, .5}}, {3, {0, .5}}},
                         {.2, .9, .4, .5, .3, .25, 0, .4, 0, .3, .8, 1},
                         {.4, .6, .5, .25, .4, .1, .6, 0, 0, .5, .1, 1},
                         2};
  const Indicator pressure{"turbidity",
                           "NTU",
                           {{1, {10, 0}}, {2, {10, 0}}, {3, {10, 0}}},
                           {9, 1, 2, 8, 6, 4, 0, 9, 0, 8, 4, 0},
                           {4, 8, missing, 8, 5, 4, 4, 0, 0, 6, 8, 0}};
  const auto x = condition(a, b, std::array{canopy, pressure}, area);
  s.require("per-indicator units", x.units.at("turbidity") == "NTU");
  const auto& row = x.composite.at(1);
  s.check("opening sample support", row.opening.support_ha - 2.85, 1e-14);
  s.check("closing sample support", row.closing.support_ha - 2.8, 1e-14);
  s.check("paired sample support drops missing and converted", row.paired_opening.support_ha - 1.2, 1e-14);
  s.check("composite opening", row.opening.mean - .5730994152046782, 1e-14);
  s.check("composite closing", row.closing.mean - .5851190476190475, 1e-14);
  s.check("paired opening", row.paired_opening.mean - .45555555555555555, 1e-14);
  s.check("paired closing", row.paired_closing.mean - .5444444444444444, 1e-14);
  s.check("paired change", row.change - 4. / 45, 1e-14);
  s.require("no physical units for index", std::isnan(row.opening.raw_mean));
  s.require("no common support", std::isnan(x.composite.at(3).change));
  const auto& c = x.indicators.at("canopy").at(1);
  s.check("indicator-specific common support", c.paired_closing.support_ha - 2.2, 1e-14);
  s.check("raw mean unaffected by clipping", c.paired_opening.raw_mean - (.2 * .8 + .9 * .4 + .4) / 2.2, 1e-14);
  s.check("clipped normalized canopy", c.paired_opening.mean - (.25 * .8 + 1 * .4 + .5) / 2.2, 1e-14);
  s.check("inverse direction", Reference{10, 0}.normalize(4) - .6, 1e-15);
  s.check("lower bound", Reference{10, 2}.normalize(11), 0);
  s.check("upper bound", Reference{10, 2}.normalize(1) - 1, 0);
  auto bad = canopy;
  bad.references.erase(2);
  s.require("reference levels must cover measured types", rejects([&] { condition(a, b, std::array{bad}); }));
  s.require("reject degenerate references", rejects([] { Reference{1, 1}.normalize(1); }));
  s.require("reject duplicate indicator", rejects([&] { condition(a, b, std::array{canopy, canopy}); }));
  bad = canopy;
  bad.weight = 0;
  s.require("reject zero weight", rejects([&] { condition(a, b, std::array{bad}); }));
}

void carbon(Suite& s) {
  const std::map<int, Pools> first{{1, {20, 10, 60, 10}}, {2, {20, 10, 20, 10}}};
  const std::map<int, Pools> last{{1, {25, 15, 60, 10}}, {2, {15, 5, 20, 10}}};
  const auto x = carbon_balance(a, b, first, last, area);
  s.check("pool opening", x.opening - 399, 1e-12);
  s.check("pool closing", x.closing - 478, 1e-12);
  s.check("area measured at both dates", x.common_ha - 4, 1e-14);
  s.check("same type stock change", x.persistent_change - 12, 1e-14);
  s.check("conversion stock change", x.conversion_change - 20, 1e-14);
  s.check("new data", x.entering_support - 110, 1e-14);
  s.check("lost data", x.leaving_support - 63, 1e-14);
  s.check("support and stock identity",
          x.opening + x.persistent_change + x.conversion_change + x.entering_support - x.leaving_support - x.closing,
          1e-12);
  s.check("opening unknown", x.unknown_opening_ha - 1.8, 1e-14);
  s.check("closing unknown", x.unknown_closing_ha - 1.55, 1e-14);
  const auto unweighted = carbon_balance(a, b, first, last);
  s.check("agree with ecosystem stocks at opening", unweighted.opening - ecology::ecosystems::carbon(a, first).total,
          1e-12);
  s.check("agree with ecosystem stocks at closing", unweighted.closing - ecology::ecosystems::carbon(b, last).total,
          1e-12);
  auto bad = last;
  bad.at(1).above = -10;
  s.require("invalid pool", rejects([&] { carbon_balance(a, b, first, bad); }));
}

void flows(Suite& s) {
  const Grid grid{5, 1, 100, {1, 1, 2, 2, -1}};
  const Service service{"water provision", "m3", "2025"};
  const std::array cap{900., 100., 500., missing, missing};
  const std::vector<Delivery> use{{0, "farms", 500}, {0, "households", 250}, {1, "farms", 100}, {2, "households", 450}};
  const auto x = supply_and_use(grid, service, cap, use);
  s.require("units and accounting period preserved", x.service.unit == "m3" && x.service.period == "2025");
  s.check("only observed ceilings", x.available - 1500, 0);
  s.require("unmeasured capacity on known type", x.unknown_cells == 1 && std::isnan(x.by_cell[3]));
  s.check("actual service use", x.used - 1300, 0);
  s.check("residual potential", x.unallocated - 200, 0);
  s.check("supply equals use", x.by_type.at(1) + x.by_type.at(2) - x.by_user.at("households") - x.by_user.at("farms"), 0);
  s.check("supply by type", x.by_type.at(1) - 850, 0);
  s.check("households", x.by_user.at("households") - 700, 0);
  s.check("transfers by type", x.transfers.at({1, "farms"}) - 600, 0);
  auto bad = use;
  bad.back().amount = 501;
  s.require("local limit binds even with aggregate surplus", rejects([&] { supply_and_use(grid, service, cap, bad); }));
  bad = use;
  bad.push_back({0, "industry", 160});
  s.require("multiple users share the cell limit", rejects([&] { supply_and_use(grid, service, cap, bad); }));
  bad = use;
  bad.push_back({2, "households", 1});
  s.require("duplicate cell and user", rejects([&] { supply_and_use(grid, service, cap, bad); }));
  bad = use;
  bad.back().cell = 3;
  s.require("unmeasured source", rejects([&] { supply_and_use(grid, service, cap, bad); }));
  bad.back().cell = 4;
  s.require("unmapped source", rejects([&] { supply_and_use(grid, service, cap, bad); }));
  s.require("units must be explicit", rejects([&] { supply_and_use(grid, Service{"water", "", "2025"}, cap, use); }));
  auto invalid = cap;
  invalid[4] = 10;
  s.require("no orphan potential", rejects([&] { supply_and_use(grid, service, invalid, use); }));
  // A model output can bound allocations but does not by itself establish use.
  const auto yield = ecology::ecosystems::water_yield(grid, {800, 800, 800, 800, 800}, {900, 900, 900, 900, 900},
                                                      {150, 150, 150, 150, 150}, {{1, {.8, true}}, {2, {.6, true}}}, 5);
  std::vector<double> ceiling;
  for (double mm : yield.yield_mm)
    ceiling.push_back(mm * grid.cell_ha() * 10);
  const auto theoretical = supply_and_use(grid, service, ceiling, {});
  s.check("yield converted from mm to m3", theoretical.available - yield.volume_m3, 1e-10);
  s.check("no measured use without deliveries", theoretical.used, 0);
}
} // namespace

int main() {
  Suite s;
  changes(s);
  condition_changes(s);
  carbon(s);
  flows(s);
  return s.done();
}
