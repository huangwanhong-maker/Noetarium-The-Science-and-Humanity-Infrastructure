#include <klimax/criticality/ising.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <iomanip>
#include <map>
#include <string>

using namespace klimax::criticality;
using Density = std::map<std::pair<int, int>, std::uint64_t>;

static Density exhaustive(int w, int h) {
  Density d;
  for (int state = 0; state < (1 << (w * h)); ++state) {
    auto spin = [&](int i, int j) { return (state >> ((i % h) * w + j % w) & 1) ? 1 : -1; };
    int E = 0, M = 0;
    for (int i = 0; i < h; ++i)
      for (int j = 0; j < w; ++j) {
        M += spin(i, j);
        E -= spin(i, j) * (spin(i + 1, j) + spin(i, j + 1));
      }
    ++d[{E, M}];
  }
  return d;
}

static Density density(const Histogram& h) {
  Density d;
  for (auto b : h.bins)
    d[{int(b.energy), int(b.order)}] += b.count;
  return d;
}

static int reference() {
  std::cout << std::setprecision(17);
  for (auto [width, height] :
       std::array<std::pair<int, int>, 7>{{{2, 2}, {3, 3}, {4, 4}, {5, 5}, {6, 6}, {7, 7}, {7, 9}}}) {
    const auto h = ising_torus(width, height);
    for (auto bin : h.bins)
      std::cout << "bin " << width << " " << height << " " << bin.energy << " " << bin.order << " " << bin.count << "\n";
    for (auto beta : {.22, .44, .63}) {
      auto t = reweight(h, beta);
      std::cout << "thermal " << width << " " << height << " " << beta << " " << t.energy_density << " "
                << t.absolute_density << " " << t.heat_capacity << " " << t.susceptibility << " "
                << t.absolute_susceptibility << " " << *t.binder << " " << *t.binder_slope << " " << t.log_mean_weight
                << "\n";
    }
    if (width >= 3 && width <= 4) {
      auto c = crossing(ising_torus(width - 1, width - 1), h, {.35, .51, double(width) / (width - 1)});
      std::cout << "root " << width << " " << c.small.beta << " " << *c.inverse_nu << " " << *c.beta_over_nu << " "
                << *c.gamma_over_nu << "\n";
    }
  }
  return 0;
}

int main(int argc, char** argv) {
  if (argc == 2 && std::string(argv[1]) == "--reference") return reference();
  calx::verification::Suite s;
  auto rejects = [&](std::string name, auto f) {
    try {
      f();
      s.require(name, false);
    } catch (const std::logic_error&) {
      s.require(name, true);
    }
  };
  for (auto [w, h] : std::array<std::pair<int, int>, 6>{{{2, 2}, {2, 5}, {3, 3}, {4, 3}, {3, 5}, {4, 4}}}) {
    const auto label = std::to_string(w) + " x " + std::to_string(h);
    auto x = ising_torus(w, h);
    auto d = density(x);
    s.require(label + " full joint spectrum", d == exhaustive(w, h));
    s.require(label + " exchange axes", d == density(ising_torus(h, w)));
    s.require(label + " ground states", d.at({-2 * w * h, w * h}) == 1 && d.at({-2 * w * h, -w * h}) == 1);
    auto hot = reweight(x, 0);
    s.check(label + " independent spins", *hot.binder - 2. / (3 * w * h), 1e-15);
    s.check(label + " mean energy", hot.energy_density, 1e-15);
    s.check(label + " overlap", hot.effective_fraction - 1, 1e-15);
    s.check(label + " largest single probability", hot.largest_weight - std::ldexp(1., -w * h), 1e-15);
    auto cold = reweight(x, 400);
    s.check(label + " ordered", *cold.binder - 2. / 3, 1e-15);
    s.check(label + " per-site energy", cold.energy_density + 2, 1e-15);
    s.check(label + " absolute connected response", cold.absolute_susceptibility, 1e-14);
    s.check(label + " signed response", cold.susceptibility - 400 * w * h, 1e-12);
    s.check(label + " log weight", cold.log_mean_weight - (800. * w * h + (1 - w * h) * std::log(2.)), 2e-12);
  }
  const auto two = ising_torus(2, 2), three = ising_torus(3, 3), four = ising_torus(4, 4);
  const auto limit = ising_torus(3, 21);
  std::uint64_t total = 0;
  for (auto b : limit.bins)
    total += b.count;
  s.require("unsigned count at boundary", total == (std::uint64_t{1} << 63));
  auto b = Bracket{.35, .50, 4. / 3};
  auto c = crossing(three, four, b);
  s.check("intersection", *c.small.binder - *c.large.binder, 5e-15);
  s.check("enumerated root", c.small.beta - .46098502837570055, 1e-13);
  s.check("thermal scaling", *c.inverse_nu - .86312236364277084, 2e-13);
  s.check("order scaling", *c.beta_over_nu - .07162940528287996, 2e-13);
  s.check("response scaling", *c.gamma_over_nu - 1.8505254913674425, 2e-13);
  s.require("crossing orientation", c.slope_difference > 0);
  const auto t = reweight(three, .44);
  const double step = 1e-6;
  auto left = reweight(three, .44 - step), right = reweight(three, .44 + step);
  s.check("analytic Binder slope", *t.binder_slope - (*right.binder - *left.binder) / (2 * step), 2e-10);
  s.check("energy fluctuation", t.heat_capacity + .44 * .44 * (right.energy_density - left.energy_density) / (2 * step),
          1e-10);
  s.check("log normalization slope", t.energy_density + (right.log_mean_weight - left.log_mean_weight) / (2 * step * 9),
          1e-10);
  auto shifted = three;
  for (auto& bin : shifted.bins) {
    bin.energy += 1.e12;
    bin.order *= -1e80;
  }
  auto calibrated = reweight(shifted, .44);
  s.check("shift and unit invariant", *calibrated.binder - *t.binder, 1e-15);
  s.check("shifted derivative", *calibrated.binder_slope - *t.binder_slope, 1e-15);
  s.check("heat under energy offset", calibrated.heat_capacity - t.heat_capacity, 1e-15);

  // A known reference-temperature sample, split bins, and duplicated rows.
  Histogram sample{1, .5, {{0, 0, 4}, {1, 1, 2}}};
  const auto u = reweight(sample, .5 + std::log(2.));
  s.check("nonzero reference", u.order_density - .2, 1e-15);
  s.check("one sample weight", u.largest_weight - .2, 1e-15);
  s.check("Kish over observations", u.effective_fraction - 25. / 27, 1e-15);
  s.check("unbounded below", *u.binder + 2. / 3, 1e-15);
  sample.bins = {{0, 0, 2}, {0, 0, 2}, {1, 1}, {1, 1}};
  s.check("merge bins", reweight(sample, u.beta).effective_fraction - u.effective_fraction, 1e-15);
  s.check("negative shift", reweight(sample, 0).order_density - std::exp(.5) / (2 + std::exp(.5)), 1e-15);
  const Histogram zero{1, 0, {{5, 0}}};
  s.require("zero order", !reweight(zero, 1).binder && !reweight(zero, 1).binder_slope);
  const std::array small{three, three, three}, large{four, four, four};
  auto same = block_crossing(small, large, b);
  s.check("identical blocks", same.beta_error, 1e-15);
  s.check("identical exponents", *same.inverse_nu_error, 1e-15);
  auto varying = small;
  for (auto& x : varying)
    for (auto& bin : x.bins)
      bin.count *= 100;
  varying[0].bins[0].count += 1;
  varying[0].bins[1].count -= 1;
  varying[1].bins[0].count -= 1;
  varying[1].bins[1].count += 1;
  const auto paired = block_crossing(varying, large, b);
  s.check("pooled root", paired.estimate.small.beta - c.small.beta, 1e-14);
  s.require("pair deletions", paired.deletions.size() == 3 && paired.beta_error > 0 && *paired.inverse_nu_error > 0);
  const auto x = paired.deletions[0].small.beta, y = paired.deletions[1].small.beta, z = paired.deletions[2].small.beta;
  s.check("three-block variance",
          paired.beta_error * paired.beta_error - 2. / 9 * ((x - y) * (x - y) + (x - z) * (x - z) + (y - z) * (y - z)),
          1e-17);
  s.check("bias sign", paired.beta_bias - 2 * ((x + y + z) / 3 - c.small.beta), 5e-16);

  rejects("zero width", [] { ising_torus(0, 4); });
  rejects("length one", [] { ising_torus(5, 1); });
  rejects("too many spins", [] { ising_torus(8, 8); });
  rejects("overflowing dimensions", [] { ising_torus(2, std::size_t(-1)); });
  rejects("missing sites", [] { reweight({0, 0, {{0, 1}}}, 0); });
  rejects("empty support", [] { reweight({1, 0, {}}, 0); });
  rejects("zero count", [] { reweight({1, 0, {{1, 1, 0}}}, 0); });
  rejects("infinite energy", [] { reweight({1, 0, {{INFINITY, 1}}}, 0); });
  rejects("missing moment", [] { reweight({1, 0, {{0, NAN}}}, 0); });
  rejects("negative beta", [&] { reweight(three, -1); });
  rejects("invalid reference", [] { reweight({1, NAN, {{1, 1}}}, 0); });
  rejects("no root", [&] { crossing(three, four, {.25, .3, 4. / 3}); });
  rejects("reversed sizes", [&] { crossing(four, three, b); });
  rejects("invalid ratio", [&] { crossing(three, four, {.35, .5, 1}); });
  rejects("reversed bracket", [&] { crossing(three, four, {.5, .35, 4. / 3}); });
  rejects("weak overlap", [&] { crossing(three, four, {.35, .5, 4. / 3, .05}); });
  rejects("zero denominator", [&] { crossing(zero, three, b); });
  rejects("coincident curves", [&] { crossing(two, {9, 0, two.bins}, b); });
  rejects("unpaired blocks", [&] { block_crossing(std::span(small).first(2), large, b); });
  varying[2].bins[0].count += 1;
  rejects("uneven blocks", [&] { block_crossing(varying, large, b); });
  varying[2] = four;
  rejects("incompatible sites", [&] { block_crossing(varying, large, b); });
  return s.done();
}
