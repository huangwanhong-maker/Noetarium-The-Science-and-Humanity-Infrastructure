#include <developmental_biology/tissues/vertex.hpp>
#include <calx/verification/check.hpp>
#include <limits>
using namespace developmental_biology::tissues;

int main() {
  calx::verification::Suite s;
  auto rejects = [&](auto test) {
    try {
      test();
      return false;
    } catch (const std::exception&) {
      return true;
    }
  };
  auto sum = [](const auto& a) { return std::accumulate(a.begin(), a.end(), 0.); };
  Sheet strip{{{0, 0}, {1, 0}, {2, 0}, {2, 1}, {1, 1}, {0, 1}},
              {{{0, 1, 4, 5}, 1., 4., 3., .2}, {{1, 2, 3, 4}, 1., 4., 4., .7}},
              .4,
              .1};
  auto a = evaluate(strip);
  s.require("one shared edge and six on the outside", a.interior_edges == 1 && a.boundary_edges == 6);
  s.check("one tension term per edge", a.energy() - 1, 1e-15);
  s.check("interior line tension", a.forces[1][1] - .4, 1e-15);
  s.require("rest lengths", a.area == std::vector<double>{1, 1} && a.perimeter == std::vector<double>{4, 4});
  auto sheet = strip;
  sheet.positions[1] = {.8, -.18};
  sheet.positions[3] = {2.2, .83};
  sheet.positions[4] = {1.15, 1.27};
  sheet.interior_tension = -.37;
  Points d{{.5, .4}, {-.6, .9}, {.71, -.83}, {.2, .35}, {-.25, .15}, {.27, -.23}};
  auto current = evaluate(sheet, d);
  // Independent symbolic derivatives from ../../tests/reference.py.
  s.check("symbolic energy", current.energy() - .517993401335047616, 2e-15);
  s.check("symbolic force", current.forces[1][1] - 1.20420358074011243, 3e-15);
  double curvature = 0;
  for (std::size_t i = 0; i < d.size(); ++i)
    for (int j = 0; j < 2; ++j)
      curvature += d[i][j] * current.hessian_vector[i][j];
  s.check("symbolic curvature", curvature - 24.5666251496348781, 2e-14);
  double error = 0, torque = 0;
  const double eps = 1e-5;
  Point2 net{};
  for (std::size_t i = 0; i < d.size(); ++i) {
    for (int j = 0; j < 2; ++j) {
      auto plus = sheet, minus = sheet;
      plus.positions[i][j] += eps;
      minus.positions[i][j] -= eps;
      const double slope = (evaluate(plus).energy() - evaluate(minus).energy()) / (2 * eps);
      error = std::max(error, std::abs(slope + current.forces[i][j]));
      net[j] += current.forces[i][j];
    }
    torque += sheet.positions[i][0] * current.forces[i][1] - sheet.positions[i][1] * current.forces[i][0];
  }
  s.check("force against energy differences", error, 2e-9);
  s.check("zero net force", std::hypot(net[0], net[1]), 3e-14);
  s.check("zero torque", torque, 3e-14);
  auto plus = sheet, minus = sheet;
  for (std::size_t i = 0; i < d.size(); ++i)
    for (int j = 0; j < 2; ++j) {
      plus.positions[i][j] += eps * d[i][j];
      minus.positions[i][j] -= eps * d[i][j];
    }
  auto fp = evaluate(plus).forces, fm = evaluate(minus).forces;
  error = 0;
  for (std::size_t i = 0; i < d.size(); ++i)
    for (int j = 0; j < 2; ++j)
      error = std::max(error, std::abs((fp[i][j] - fm[i][j]) / (2 * eps) + current.hessian_vector[i][j]));
  s.check("Hessian action against negative force differences", error, 4e-9);
  Points w = d;
  std::reverse(w.begin(), w.end());
  auto hw = evaluate(sheet, w).hessian_vector;
  double skew = 0;
  for (std::size_t i = 0; i < d.size(); ++i)
    for (int j = 0; j < 2; ++j)
      skew += hw[i][j] * d[i][j] - w[i][j] * current.hessian_vector[i][j];
  s.check("Maxwell reciprocity", skew, 3e-14);
  double rigid = 0;
  for (auto p : evaluate(sheet, Points(6, {.34, -.61})).hessian_vector)
    rigid += std::hypot(p[0], p[1]);
  s.check("translations in Hessian nullspace", rigid, 4e-14);
  double rigid_large = 0;
  for (auto p : evaluate(sheet, Points(6, {1e16, 1e16})).hessian_vector)
    rigid_large += std::hypot(p[0], p[1]);
  s.check("rigid perturbation cancels before contraction", rigid_large, 0.);
  auto translated = strip;
  for (auto& p : translated.positions) {
    p[0] += 1e10;
    p[1] += 1e10;
  }
  s.check("translation with large coordinates", evaluate(translated).energy() - a.energy(), 1e-15);
  auto move = strip;
  move.positions[4] = {1.39, 1.4};
  move.boundary_tension = move.interior_tension = 0;
  auto run = relax(move, {0, 1, 2, 3, 5}, 1500, 1e-8, 30.);
  s.require("backtracking convergence", run.converged && run.energies.size() > 2 && run.energies.back() < 1e-14);
  s.require("monotonicity", std::is_sorted(run.energies.rbegin(), run.energies.rend()));
  s.require("pinned point", run.sheet.positions[1] == move.positions[1]);
  s.require("step cap", !relax(move, {}, 0).converged);
  auto split = divide_cell(strip, 0, {0, .25}, {0, 1});
  auto b = evaluate(split);
  s.require("shared edge split in neighbour", split.positions.size() == 8 && split.cells.at(1).vertices.size() == 5 &&
                                                  split.cells.size() == 3 && b.interior_edges == 3 &&
                                                  b.boundary_edges == 7);
  s.check("division preserves area", sum(b.area) - 2, 1e-15);
  s.check("daughter area", b.area[0] - .25, 1e-15);
  s.check("target inheritance", split.cells[0].area_target + split.cells.back().area_target - 1, 1e-15);
  s.check("shape index inheritance", split.cells[0].perimeter_target - 2, 1e-15);
  Sheet square{{{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}, {{{0, 1, 2, 3}, 4, 8}}};
  const auto rescaled = divide_cell(square, 0, {0, 0}, {0, 1e308});
  s.check("division invariant to normal magnitude", evaluate(rescaled).area[0] - 2., 0.);
  Sheet patch{{{-.1, 0}, {.1, 0}, {-1, 1}, {1, 1}, {1, -1}, {-1, -1}},
              {{{0, 1, 3, 2}, 1, 4}, {{1, 0, 5, 4}, 1, 4}, {{0, 2, 5}, 1, 4}, {{1, 4, 3}, 1, 4}}};
  auto changed = exchange(patch, 0, 1, .3);
  auto stats = evaluate(changed);
  s.require("T1 opposite neighbours gain the interface",
            changed.cells[0].vertices.size() == 3 && changed.cells[1].vertices.size() == 3 &&
                changed.cells[2].vertices.size() == 4 && changed.cells[3].vertices.size() == 4);
  s.require("T1 incidence counts", stats.interior_edges == 5 && stats.boundary_edges == 4);
  s.check("T1 area conserved", sum(stats.area) - sum(evaluate(patch).area), 1e-15);
  s.check("T1 new length", changed.positions[1][1] - changed.positions[0][1] - .3, 1e-15);
  s.require("reject exchange through boundary", rejects([&] { exchange(patch, 0, 1, 3); }));
  s.require("reject boundary junction", rejects([&] { exchange(strip, 1, 4, .1); }));
  s.require("line through existing vertex", rejects([&] { divide_cell(strip, 0, {0, 0}, {1, 1}); }));
  s.require("line outside", rejects([&] { divide_cell(strip, 0, {0, -1}, {0, 1}); }));
  auto invalid = [&](auto change) {
    auto t = strip;
    change(t);
    return rejects([&] { evaluate(t); });
  };
  s.require("nonfinite vertex", invalid([](auto& t) { t.positions[0][0] = NAN; }));
  s.require("bad modulus", invalid([](auto& t) { t.cells[0].area_modulus = -1; }));
  s.require("degenerate edge", invalid([](auto& t) { t.positions[1] = t.positions[0]; }));
  s.require("out of range", invalid([](auto& t) { t.cells[1].vertices[3] = 99; }));
  s.require("repeated vertex", invalid([](auto& t) { t.cells[1].vertices[3] = 1; }));
  s.require("orientation", invalid([](auto& t) { t.cells[1].vertices = {1, 4, 3, 2}; }));
  s.require("third face on edge", invalid([](auto& t) { t.cells.push_back(t.cells[1]); }));
  s.require("disconnected fan", rejects([&] {
              evaluate({{{0, 0}, {1, 0}, {0, 1}, {-1, 0}, {0, -1}}, {{{0, 1, 2}, 1, 4}, {{0, 3, 4}, 1, 4}}});
            }));
  s.require("positive area with crossing",
            rejects([&] { evaluate({{{0, 0}, {4, 0}, {0, 1}, {1, 1}}, {{{0, 1, 2, 3}, 1, 4}}}); }));
  s.require("nested faces", rejects([&] {
              evaluate({{{0, 0}, {5, 0}, {0, 5}, {1, 1}, {2, 1}, {1, 2}}, {{{0, 1, 2}, 1, 4}, {{3, 4, 5}, 1, 4}}});
            }));
  // An extra triangle joining existing interior junctions can be
  // nested without containing a foreign vertex or crossing any edge.
  Sheet hex;
  Points inner{{2, 0}, {1, 2}, {-1, 2}, {-2, 0}, {-1, -2}, {1, -2}};
  hex.positions = inner;
  for (auto p : inner)
    hex.positions.push_back({2 * p[0], 2 * p[1]});
  hex.cells.push_back({{0, 1, 2, 3, 4, 5}, 1, 4});
  for (std::size_t i = 0; i < 6; ++i) {
    const auto j = (i + 1) % 6;
    hex.cells.push_back({{j, i, i + 6, j + 6}, 1, 4});
  }
  s.check("complete interior fans", sum(evaluate(hex).area) - 48., 0.);
  hex.cells.push_back({{0, 2, 4}, 1, 4});
  s.require("reject disconnected wedge over complete fan", rejects([&] { evaluate(hex); }));
  s.require("wrong tangent dimension", rejects([&] { evaluate(strip, {{0, 0}}); }));
  return s.done();
}
