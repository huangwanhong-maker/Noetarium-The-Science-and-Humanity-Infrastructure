#include <klimax/criticality/activity.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>

using namespace klimax::criticality::activity;

static int reference() {
  std::cout << std::setprecision(17);
  for (unsigned length : {3, 4, 5, 6, 7, 8, 9, 10}) {
    Ring ring(length);
    for (double rate : {.7, 3.297848, 6.5}) {
      auto qs = conditioned(ring, rate);
      auto h = interior(ring, rate, qs);
      auto flow = advance(ring, rate, ring.start(3), 1.35);
      auto obs = observe(ring, flow.conditional);
      auto sample = observe(ring, h.probabilities);
      std::cout << "law " << length << " " << rate << " " << qs.lifetime << " " << flow.log_survival;
      for (const auto* x : {&qs.observables, &sample, &obs})
        for (auto p : x->counts)
          std::cout << " " << p;
      std::cout << "\n";
    }
    if (length >= 7) {
      auto c = crossing(Ring(length - 1), ring, 2.8, 4.1, 1e-4, 1.e-8);
      std::cout << "cross " << length << " " << c.lambda << " " << c.ratio << " " << c.density_exponent << " "
                << c.dynamical_exponent << " " << c.inverse_nu << "\n";
    }
  }
  return 0;
}

int main(int argc, char** argv) {
  if (argc == 2 && std::string(argv[1]) == "--reference") return reference();
  calx::verification::Suite s;
  auto reject = [&](std::string name, auto f) {
    try {
      f();
      s.require(name, false);
    } catch (const std::logic_error&) {
      s.require(name, true);
    }
  };
  const std::array<unsigned, 10> classes = {4, 6, 8, 13, 18, 30, 46, 78, 126, 224};
  for (unsigned l = 3; l <= 12; ++l) {
    const std::string name = "L=" + std::to_string(l) + " ";
    Ring ring(l);
    s.require(name + "binary bracelets", ring.size() == classes[l - 3]);
    const auto full = (Mask(1) << l) - 1;
    std::vector<unsigned> total(ring.size());
    unsigned errors = 0;
    // Verify strong lumpability against every word and both types of move.
    for (Mask word = 0; word <= full; ++word) {
      const auto i = ring.index(word);
      ++total[i];
      std::map<std::size_t, std::pair<int, int>> rates;
      for (auto e : ring[i].edges)
        rates[e.to] = {int(e.loss), int(e.contact)};
      for (unsigned k = 0; k < l; ++k) {
        const Mask flag = Mask(1) << k;
        const auto j = ring.index(word ^ flag);
        if (flag & word)
          --rates[j].first;
        else {
          if (word & (Mask(1) << ((k + l - 1) % l))) --rates[j].second;
          if (word & (Mask(1) << ((k + 1) % l))) --rates[j].second;
        }
      }
      for (auto [j, value] : rates)
        if (value.first || value.second) ++errors;
    }
    for (std::size_t i = 0; i < ring.size(); ++i)
      if (ring[i].multiplicity != total[i]) ++errors;
    s.require(name + "every generator row and multiplicity", !errors);
    const double lambda = 3.297848;
    const auto qs = conditioned(ring, lambda);
    const auto h = interior(ring, lambda, qs);
    auto late = advance(ring, lambda, qs.probabilities, 2.75);
    s.check(name + "left eigenpair residual", qs.residual, 1.e-12);
    s.check(name + "right eigenpair residual", h.residual, 2.e-10);
    s.check(name + "exponential survival", late.log_survival + 2.75 / qs.lifetime, 5.e-12);
    s.check(name + "dual density at one seed",
            h.survival_weight[ring.index(1)] / h.survival_weight[ring.index(full)] - qs.observables.density, 1e-12);
    s.require(name + "interior bias", h.density > qs.observables.density);
    long double mean = 0, change = 0;
    Law residual(ring.size());
    for (std::size_t i = 1; i < ring.size(); ++i) {
      mean += h.survival_weight[i] * qs.probabilities[i];
      change += std::abs(late.conditional[i] - qs.probabilities[i]);
      for (auto e : ring[i].edges) {
        auto flow = h.probabilities[i] * h.rate(i, e);
        residual[e.to] += flow;
        residual[i] -= flow;
      }
    }
    s.check(name + "normalized right eigenvector", double(mean) - 1, 1e-13);
    s.check(name + "conditional invariance", double(change), 1e-11);
    s.check(name + "no extinction in transformed dynamics", residual[0], 0.);
    s.check(name + "conditioned flux balance",
            std::accumulate(residual.begin(), residual.end(), 0., [](double x, double y) { return x + std::abs(y); }),
            3.e-11);
    // Independent unit lifetimes at zero activation.
    const auto time = 1.125;
    const auto q = std::exp(-time);
    auto free = advance(ring, 0, ring.start(full), time);
    auto f = observe(ring, free.conditional);
    const double extinct = std::pow(1 - q, l);
    s.check(name + "independent extinction", free.extinction_probability - extinct, 1e-14);
    s.check(name + "independent survivor density", f.density - q / (1 - extinct), 1e-13);
    s.require(name + "uniformization tail", free.omitted_bound < 1e-18);
    auto no_birth = conditioned(ring, 0);
    s.check(name + "single remaining site", no_birth.observables.density - 1. / l, 1e-16);
    auto dual = interior(ring, 0, no_birth);
    s.check(name + "zero-rate survival weights", dual.survival_weight[ring.index(full)] - l, 1e-12);
  }

  const Ring ring(6);
  auto start = ring.start(5);
  auto full = advance(ring, 3, start, 9);
  auto early = advance(ring, 3, start, 4);
  auto late = advance(ring, 3, early.conditional, 5);
  s.check("killed semigroup", early.log_survival + late.log_survival - full.log_survival, 2e-14);
  for (std::size_t k = 0; k < full.conditional.size(); ++k)
    s.check("conditional propagator", late.conditional[k] - full.conditional[k], 1e-14);
  const auto long_run = advance(ring, 0, ring.start(1), 1200);
  s.check("log survival beyond exponential underflow", long_run.log_survival + 1200, 5e-11);
  auto tiny = advance(ring, 2, ring.start(1), 1e-19);
  s.check("short time extinction", tiny.extinction_probability / 1e-19 - 1, 1e-12);
  auto zero = advance(ring, 1, start, 0);
  s.require("time zero unchanged", zero.conditional == start && zero.steps == 0 && zero.log_survival == 0);
  auto seven = Ring(7);
  auto result = crossing(ring, seven, 2.9, 4.1);
  s.check("moment crossing", result.lambda - 3.89831630, 1e-7);
  s.require("bounded root", result.width <= 1e-7 && result.width >= 0);
  auto refined = crossing(ring, seven, 3.7, 4.1, 5e-5, 1e-9);
  s.check("slope stability", refined.inverse_nu - result.inverse_nu, 2.e-6);
  s.check("density scaling", refined.density_exponent - result.density_exponent, 1e-6);

  reject("too small", [] { Ring r(2); });
  reject("size guard", [] { Ring r(24); });
  reject("outside", [&] { ring.start(64); });
  reject("extinct start", [&] { ring.start(0); });
  reject("invalid rate", [&] { conditioned(ring, -1); });
  reject("nonfinite rate", [&] { conditioned(ring, INFINITY); });
  reject("tolerance", [&] { conditioned(ring, 3, {0, 1}); });
  reject("missing state", [&] { observe(ring, Law(2)); });
  reject("negative mass", [&] {
    auto p = start;
    p[1] = -1;
    observe(ring, p);
  });
  reject("leak to zero", [&] {
    auto p = start;
    p[0] = 1;
    observe(ring, p);
  });
  reject("improper mass", [&] {
    auto p = start;
    p[1] = 1;
    observe(ring, p);
  });
  reject("unsupported time", [&] { advance(ring, 1, start, -1); });
  reject("budget", [&] { advance(ring, 2, start, 10, 1); });
  reject("equal lengths", [&] { crossing(ring, ring, 3, 4); });
  reject("unbracketed", [&] { crossing(ring, seven, 3, 3.3); });
  try {
    conditioned(ring, 2, {1e-12, 1});
    s.require("iteration budget", false);
  } catch (const std::runtime_error&) {
    s.require("iteration budget", true);
  }
  try {
    interior(ring, 2, conditioned(ring, 3));
    s.require("wrong generator", false);
  } catch (const std::runtime_error&) {
    s.require("wrong generator", true);
  }
  return s.done();
}
