#include <astronomy/interferometry/imaging.hpp>
#include <calx/verification/check.hpp>
#include <filesystem>
#include <iostream>

using namespace astronomy::interferometry;
namespace {
template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::exception&) {
    return true;
  }
  return false;
}

void closures(calx::verification::Suite& s) {
  const std::array<std::string, 4> id{"A", "B", "C", "D"};
  const std::array<Complex, 4> gain{Complex{.2, .3}, Complex{-.1, 2.}, Complex{1.3, .7}, Complex{0, -1.1}};
  const std::array<double, 4> x{.4, 1., -.3, .2}, y{-.1, .2, 1., -.6};
  const std::array<Component, 2> sky{{{{0, 0}, 1}, {{.33, .05}, .42}}};
  Snapshot truth, damaged;
  for (int i = 0; i < 4; ++i)
    for (int j = i + 1; j < 4; ++j) {
      UVW u{x[i] - x[j], y[i] - y[j]};
      Datum d{u, predict(u, sky), .02};
      truth.add(id[i], id[j], d);
      damaged.add(id[j], id[i], d.corrupt(gain[i], gain[j]).reverse());
    }
  auto phase = truth.triangle("A", "B", "C"), noisy = damaged.triangle("A", "B", "C");
  s.check("asymmetric source phase vs independent complex product", std::abs(phase.value - .28408010907413117), 1e-13);
  s.check("station gains cancel from closure phase", std::abs(noisy.value - phase.value), 1e-13);
  s.check("triangle reversed", std::abs(phase.value + truth.triangle("A", "C", "B").value), 1e-13);
  s.check("propagated phase error unchanged under unit rescaling", std::abs(noisy.sigma - phase.sigma), 1e-15);
  auto q = truth.log_amplitude("A", "B", "C", "D"), r = damaged.log_amplitude("A", "B", "C", "D");
  s.check("station gains cancel from log closure amplitude", std::abs(q.value - r.value), 1e-13);
  s.check("orientation of the visibility",
          std::abs(truth.get("C", "A").visibility - std::conj(truth.get("A", "C").visibility)), 0);
  s.require("baseline cannot be repeated", rejects([&] { truth.add("C", "A", truth.get("C", "A")); }));
  s.require("unknown station", rejects([&] { truth.triangle("A", "B", "E"); }));
  s.require("zero gain", rejects([&] { truth.get("B", "C").corrupt(0., 1.); }));
  Snapshot zero;
  for (auto t : {"A", "B"})
    zero.add(t, "C", {{0, 0}, 1., .1});
  zero.add("B", "A", {{0, 0}, 0., .1});
  s.require("no phase at a null", rejects([&] { zero.triangle("A", "B", "C"); }));
}

void imaging(calx::verification::Suite& s) {
  Grid grid{17, .001};
  const std::size_t a = 8 * 17 + 6, b = 11 * 17 + 12;
  const std::array<Component, 2> sky{{{grid.direction(a), 1}, {grid.direction(b), -.45}}};
  std::vector<Datum> vis;
  for (int k = 1; k <= 113; ++k) {
    const double angle = 2.4 * k, r = 485 * std::sqrt(k / 113.);
    const UVW u{r * std::cos(angle), r * std::sin(angle), 8000. * std::sin(k * .37)};
    vis.push_back({u, predict(u, sky), .01 * (1 + k % 2)});
  }
  const Synthesis obs(grid, vis);
  s.check("unit point response at beam centre", std::abs(obs.beam()[grid.size() / 2] - 1), 1e-13);
  s.check("thermal weighting counts each measured visibility once",
          std::abs(obs.thermal_noise() - .01 / std::sqrt(56 + 57 * .25)), 1e-14);
  const auto result = obs.clean({.35, 1e-10, 500});
  s.require("signed CLEAN reaches threshold", result.converged && result.iterations < 200);
  s.check("positive flux with nonzero w", std::abs(result.components[a] - 1), 2e-9);
  s.check("negative flux with nonzero w", std::abs(result.components[b] + .45), 2e-9);
  double elsewhere = 0;
  for (std::size_t i = 0; i < grid.size(); ++i)
    if (i != a && i != b) elsewhere += std::abs(result.components[i]);
  s.check("no spurious components", elsewhere, 1e-10);
  double error = 0;
  for (auto z : result.visibilities)
    error = std::max(error, std::abs(z));
  s.check("residual in visibility space", error, 3e-10);
  const auto restored = obs.restore(result.components, 2 * grid.pitch);
  s.check("Gaussian restoring beam", std::abs(restored[a + 1] - (.5 - .45 * std::exp2(-34.))), 1e-9);
  auto first = obs.clean({1, 0, 1});
  s.require("iteration limit reported", !first.converged && first.iterations == 1);
  std::vector<unsigned char> mask(grid.size());
  mask[b] = 1;
  auto pos = obs.clean({.2, 0, 10, true}, mask);
  s.require("positivity inside a mask", pos.converged && pos.iterations == 0);
  mask[b] = 0;
  s.require("empty mask fails", rejects([&] { obs.clean({}, mask); }));
  s.require("bad gain", rejects([&] { obs.clean({1.1}); }));
  s.require("even grid without central pixel", rejects([&] { Synthesis bad({10, .001}, vis); }));
  vis[0].sigma = 0;
  s.require("zero noise", rejects([&] { Synthesis bad(grid, vis); }));
}

void m87(calx::verification::Suite& s) {
  const auto path = std::string(SCIENCE_DATA) + "/eht-m87/april11.csv";
  if (!std::filesystem::exists(path)) {
    std::cout << "skipped: run interferometry/tests/prepare.py after fetching eht-m87\n";
    return;
  }
  std::ifstream file(path);
  const auto rows = read_eht(file);
  std::size_t n = 0, triangles = 0;
  Complex sum = 0;
  std::vector<double> amp;
  for (const auto& [time, data] : rows) {
    n += data.size();
    for (const auto& [pair, d] : data.baselines()) {
      double r = std::hypot(d.baseline.u, d.baseline.v) * 1e-9;
      if (r >= 3.4 && r < 3.6) amp.push_back(std::abs(d.visibility));
    }
    const auto good = [&](std::string i, std::string j) {
      if (!data.has(i, j)) return false;
      auto x = data.get(i, j);
      return std::abs(x.visibility) >= 7 * x.sigma;
    };
    if (good("AA", "AZ") && good("AZ", "LM") && good("LM", "AA")) {
      sum += std::polar(1., data.triangle("AA", "AZ", "LM").value);
      ++triangles;
    }
  }
  s.require("M87 high band April 11, 2017", rows.size() == 801 && n == 8058);
  s.require("synchronous AA-AZ-LM triangles above 7 sigma", triangles == 395);
  s.check("mean phase vs NumPy", std::abs(std::arg(sum) - .9195086505651144), 1e-12);
  s.check("mean resultant length vs NumPy", std::abs(std::abs(sum) / triangles - .9450718820148902), 1e-12);
  std::ranges::sort(amp);
  s.check("median amplitude 3.4–3.6 Gλ", std::abs((amp.at(amp.size() / 2) + amp.at((amp.size() - 1) / 2)) / 2 - .07789129),
          1e-11);
}
} // namespace
int main() {
  calx::verification::Suite s;
  s.check("stable noncoplanar phase", std::abs(fringe({0, 0, 5e17}, {1e-9, 0}) - Complex(0, 1)), 1e-14);
  Component g{{0, 0}, 3, .02, .01};
  s.check("zero-spacing flux", std::abs(g.visibility({0, 0}) - 3.), 1e-15);
  s.check("Gaussian half-power baseline", std::abs(g.visibility({0, 2 * std::numbers::ln2 / (pi * .02)}) - 1.5), 1e-12);
  g.angle = pi / 2;
  s.check("rotated Gaussian", std::abs(g.visibility({2 * std::numbers::ln2 / (pi * .02), 0}) - 1.5), 1e-12);
  g.ring_radius = .05;
  s.check("first Bessel zero of a thin ring", std::abs(g.visibility({2.404825557695773 / (.1 * pi), 0})), 1e-12);
  s.require("reject noncoplanar extended source", rejects([&] { g.visibility({1, 2, 3}); }));
  s.require("invalid direction cosines", rejects([] { fringe({0, 0}, {.9, .9}); }));
  std::istringstream bad("3,AA,BB,4,5,-2,0,.1");
  s.require("reject negative amplitude", rejects([&] { read_eht(bad); }));
  closures(s);
  imaging(s);
  m87(s);
  return s.done();
}
