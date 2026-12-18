#include <chemistry/thermonet/prediction.hpp>
#include <chemistry/thermonet/rates.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numeric>
#include <string_view>

namespace {
using namespace chemistry::thermonet;
using calx::verification::Suite;
using P = Property;
constexpr double nan_value = std::numeric_limits<double>::quiet_NaN();

template <class E = std::invalid_argument, class F> void rejects(Suite& s, std::string_view name, F f) {
  bool caught = false;
  try {
    f();
  } catch (const E&) {
    caught = true;
  }
  s.require(name, caught);
}

double evaluate_row(const Vector& row, const Vector& values) {
  return std::inner_product(row.begin(), row.end(), values.begin(), 0.);
}

void basis(Suite& s) {
  const ThermalModel model({{"phase A", {1}}, {"phase B", {1}}}, 400, 100, 1200, 2);
  s.require("thermal coordinates", model.size() == 2 && model.parameters() == 10 && model.stride() == 5 &&
                                       model.species(0).name == "phase A" && model.reference() == 400);
  const Vector nu{-1, 1}, theta{0, 0, 0, 0, 0, 100, 230, 50, 4, 2};
  auto eval = [&](P p, double t) { return evaluate_row(model.reaction(nu, p, t), theta); };
  double h = 0, entropy = 0, g = 0, cp = 0, log_k = 0;
  // The supplied polynomial is exactly 48 + 2*(T/400)^2.
  for (int i = 100; i <= 1200; ++i) {
    const double t = i;
    const double H = 40000 + 48 * (t - 400) + (2. / 3) * (t * t * t - 400. * 400 * 400) / 160000;
    const double S = 230 + 48 * std::log(t / 400) + (t * t - 160000) / 160000;
    h = std::max(h, std::abs(eval(P::enthalpy, t) - H));
    entropy = std::max(entropy, std::abs(eval(P::entropy, t) - S));
    g = std::max(g, std::abs(eval(P::gibbs, t) - (H - t * S)));
    cp = std::max(cp, std::abs(eval(P::heat_capacity, t) - (48 + 2 * t * t / 160000)));
    log_k = std::max(log_k, std::abs(eval(P::log_equilibrium, t) - (S - H / t) / R));
  }
  s.check("integrated Kirchhoff enthalpy", h, 6e-11, "J/mol");
  s.check("absolute-temperature entropy integral", entropy, 2e-13, "J/(mol K)");
  s.check("G = H - TS over full temperature interval", g, 2e-10, "J/mol");
  s.check("quadratic Cp", cp, 3e-14, "J/(mol K)");
  s.check("dimensionless natural log K", log_k, 4e-14);
  const double t = std::nextafter(400., 500.);
  const double x = (t - 400) / 400;
  const auto tiny = model.standard(0, P::gibbs, t);
  s.check("quadratic Gibbs cancellation next to reference", tiny[2] / (-200 * x * x) - 1, 5e-16);
  s.check("quartic Gibbs cancellation next to reference", tiny[4] / (-400 * std::pow(x, 4) / 12) - 1, 8e-16);
  const double mid = 720., step = 0.005;
  const double derivative = (eval(P::log_equilibrium, mid + step) - eval(P::log_equilibrium, mid - step)) / (2 * step);
  s.check("van't Hoff slope", derivative - eval(P::enthalpy, mid) / (R * mid * mid), 1e-11);
  s.check("explicit stoichiometric scaling",
          evaluate_row(model.reaction(Vector{2, -2}, P::log_equilibrium, 500), theta) + 2 * eval(P::log_equilibrium, 500),
          1e-13);
}

void balance(Suite& s) {
  const ThermalModel m({{"ice", {2, 1}}, {"liquid", {2, 1}}, {"vapor", {2, 1}}}, 300, 250, 380, 1);
  bool closes = true;
  for (auto p : {P::enthalpy, P::entropy, P::gibbs, P::heat_capacity, P::log_equilibrium})
    for (double t : {270., 300., 350.}) {
      auto a = m.reaction(Vector{-1, 1, 0}, p, t), b = m.reaction(Vector{0, -1, 1}, p, t),
           c = m.reaction(Vector{-1, 0, 1}, p, t);
      for (std::size_t i = 0; i < a.size(); ++i)
        closes &= a[i] + b[i] == c[i];
    }
  s.require("all thermal properties close the phase cycle", closes);
  const ThermalModel ionic({{"pair", {1, 1, 0}}, {"plus", {1, 0, 1}}, {"minus", {0, 1, -1}}, {"neutral", {0, 1, 0}}}, 300,
                           250, 400);
  s.require("fractional balanced stoichiometry", ionic.reaction(Vector{-0.5, 0.5, 0.5, 0}, P::entropy, 300)[1] == -0.5);
  rejects(s, "explicit charge balance", [&] { ionic.reaction(Vector{-1, 1, 0, 1}, P::entropy, 300); });
  rejects(s, "element imbalance", [&] { ionic.reaction(Vector{-1, 0, 0, 1}, P::entropy, 300); });
  rejects(s, "reject one-sided reaction", [&] { m.reaction(Vector{0, 0, 1}, P::gibbs, 300); });
  rejects(s, "reject nonfinite stoichiometry", [&] { m.reaction(Vector{-1, nan_value, 1}, P::gibbs, 300); });
  rejects(s, "reject wrong stoichiometric length", [&] { m.reaction(Vector{-1, 1}, P::gibbs, 300); });
  s.check("rate ratio at non-unit standard concentration",
          log_equilibrium_from_rates(6, 2, 1, 300, 120000) - std::log(3 * R * 300 / 120000), 2e-15);
  s.check("log ratio without overflow", log_equilibrium_from_rates(1e300, 1e-300, 0, 300) - 600 * std::log(10.), 4e-13);
  rejects(s, "zero rate", [&] { log_equilibrium_from_rates(0, 1, 0, 300); });
  rejects(s, "nonpositive standard pressure", [&] { log_equilibrium_from_rates(1, 1, 0, 300, -1); });
  rejects(s, "duplicate phase names", [] { ThermalModel bad({{"x", {1}}, {"x", {1}}}, 300, 250, 400); });
  rejects(s, "mismatched conservation columns", [] { ThermalModel bad({{"x", {1}}, {"y", {1, 2}}}, 300, 250, 400); });
  rejects(s, "missing composition", [] { ThermalModel bad({{"x", {0}}}, 300, 250, 400); });
  rejects(s, "unsupported Cp degree", [] { ThermalModel bad({{"x", {1}}}, 300, 250, 400, 3); });
  rejects(s, "invalid reference", [] { ThermalModel bad({{"x", {1}}}, 200, 250, 400); });
  rejects<std::out_of_range>(s, "outside thermal validity", [&] { m.standard(1, P::entropy, 249); });
  rejects<std::out_of_range>(s, "unknown species", [&] { m.standard(3, P::entropy, 300); });
  rejects(s, "ln K needs a reaction", [&] { m.standard(0, P::log_equilibrium, 300); });
}

void equilibrium(Suite& s) {
  const ThermalModel m({{"crystal", {2, 1}}, {"liquid", {2, 1}}}, 350, 250, 450);
  const Vector nu{-1, 1};
  auto row = [&](P p) { return m.reaction(nu, p, 350); };
  std::vector<Observation> data{
      {{row(P::enthalpy), 100}, 17500}, {{row(P::entropy), 0.5}, 50}, {{row(P::heat_capacity), 1}, 0}};
  const Fit fit(data);
  const auto x = crossing(m, fit, nu, 320, 390);
  s.check("zero Gibbs energy at crossing", x.temperature.value - 350, 1e-11, "K");
  s.check("analytic equilibrium temperature uncertainty", x.temperature.standard_error - std::sqrt(16.25), 1e-11, "K");
  s.check("enthalpy at crossing", x.enthalpy.value - 17500, 1e-9, "J/mol");
  s.check("crossing covariance", x.covariance_T_H - 200, 3e-10);
  s.check("Gibbs slope", x.derivative + 50, 1e-12);
  s.check("non-unit equilibrium target", crossing(m, fit, nu, 330, 380, (50 - 17500. / 360) / R).temperature.value - 360,
          1e-10, "K");
  s.check("reverse reaction", crossing(m, fit, Vector{1, -1}, 300, 390).enthalpy.value + 17500, 1e-9);
  rejects<std::domain_error>(s, "same-sign endpoints", [&] { crossing(m, fit, nu, 390, 420); });
  rejects(s, "empty interval", [&] { crossing(m, fit, nu, 370, 350); });
  rejects<std::domain_error>(s, "unidentified entropy", [&] { crossing(m, Fit(std::span(data).first(1)), nu, 300, 380); });
  auto flat = data;
  for (auto& obs : flat)
    obs.value = 0;
  rejects<std::domain_error>(s, "plateau has no isolated crossing", [&] { crossing(m, Fit(flat), nu, 300, 380); });

  // Nonzero Cp changes the reported enthalpy when the crossing moves.
  data[0].value = 18100;
  data[2].value = 20;
  const auto base = crossing(m, Fit(data), nu, 300, 400);
  double dt = 0, dh = 0;
  for (std::size_t j = 0; j < data.size(); j++) {
    auto plus = data, minus = data;
    const double step = data[j].instrument.sigma * 0.001;
    plus[j].value += step;
    minus[j].value -= step;
    const auto xp = crossing(m, Fit(plus), nu, 300, 400), xm = crossing(m, Fit(minus), nu, 300, 400);
    dt = std::max(dt, std::abs((xp.temperature.value - xm.temperature.value) / (2 * step) - base.temperature.weights[j]));
    dh = std::max(dh, std::abs((xp.enthalpy.value - xm.enthalpy.value) / (2 * step) - base.enthalpy.weights[j]));
  }
  s.check("temperature sensitivity under refitting", dt, 2e-8);
  s.check("moving-point enthalpy sensitivity under refitting", dh, 8e-7);
  const auto stationary = Fit(data).estimate(m.reaction(nu, P::enthalpy, base.temperature.value));
  s.require("moving uncertainty differs from fixed-temperature uncertainty",
            std::abs(stationary.standard_error - base.enthalpy.standard_error) > 10);
}
void rates(Suite& s) {
  const ThermalModel m({{"A", {1}}, {"B", {1}}, {"C", {1}}}, 300, 270, 350);
  std::vector<RatePair> pairs{{{-1, 1, 0}, 300, {3, .12, {.09}}, {1, .04, {.01}}},
                              {{0, -1, 1}, 300, {5, .08, {-.03}}, {2, .10, {.03}}},
                              {{1, 0, -1}, 300, {1, .06, {.11}}, {6, .05, {.02}}}};
  const RateNetwork network(m, pairs);
  s.require("one kinetic cycle", network.joint().rank() == 5 && network.joint().degrees_of_freedom() == 1);
  // Direct covariance-metric projection onto a single Wegscheider hyperplane.
  Vector y, source, variance, vc;
  double noise = 0, residual = 0;
  for (const auto& p : pairs)
    for (auto x : {p.forward, p.reverse}) {
      const int sign = y.size() % 2 ? -1 : 1;
      y.push_back(std::log(x.rate));
      source.push_back(x.log_shared[0]);
      variance.push_back(x.log_sigma * x.log_sigma);
      noise += sign * source.back();
      residual += sign * y.back();
    }
  double total = noise * noise;
  for (std::size_t i = 0; i < 6; ++i) {
    total += variance[i];
    vc.push_back((i % 2 ? -1 : 1) * variance[i] + noise * source[i]);
  }
  double correction = 0, cov = 0, roundtrip = 0;
  for (std::size_t i = 0; i < 3; ++i) {
    const auto a = network.pair(i);
    const auto j = 2 * i;
    correction = std::max({correction, std::abs(a.log_forward.value - y[j] + vc[j] * residual / total),
                           std::abs(a.log_reverse.value - y[j + 1] + vc[j + 1] * residual / total)});
    cov = std::max({cov, std::abs(a.log_rate_covariance - source[j] * source[j + 1] + vc[j] * vc[j + 1] / total),
                    std::abs(a.log_forward.standard_error * a.log_forward.standard_error - variance[j] -
                             source[j] * source[j] + vc[j] * vc[j] / total)});
    roundtrip += a.log_equilibrium.value;
  }
  s.check("joint correction against covariance projection", correction, 2e-14);
  s.check("joint covariance against analytic conditional covariance", cov, 3e-15);
  s.check("cycle of adjusted ratios", roundtrip, 2e-14);
  s.check("kinetic measurement incompatibility", network.joint().chi_square() - residual * residual / total, 3e-14);
  rejects<std::domain_error>(s, "ratios at one temperature cannot identify enthalpy",
                             [&] { network.thermal(m.reaction(pairs[0].stoichiometry, P::enthalpy, 300)); });

  const ThermalModel dimer({{"X2", {2}}, {"X", {1}}}, 300, 230, 400);
  const Vector nu{-1, 2};
  const std::array<RatePair, 1> one{{{nu, 330, {2, .03}, {3, .12}}}};
  const RateNetwork raw(dimer, one, {}, {}, 85000);
  const auto free = raw.pair(0);
  const double converted = log_equilibrium_from_rates(2, 3, 1, 330, 85000);
  s.check("dissociation ratio at supplied standard pressure", free.log_equilibrium.value - converted, 1e-14);
  s.check("pair alone preserves measured forward log rate", free.log_forward.value - std::log(2.), 2e-14);
  const auto ratio = dimer.reaction(nu, P::log_equilibrium, 330);
  const auto anchor = Anchor{ratio, converted + 0.2};
  const RateNetwork hard(dimer, one, {}, std::array{anchor}, 85000);
  s.check("thermal anchor fixes rate ratio", hard.pair(0).log_equilibrium.standard_error, 0);
  s.check("weighted shift under hard equilibrium constraint",
          hard.pair(0).log_forward.value - std::log(2.) - 0.2 * .03 * .03 / (.03 * .03 + .12 * .12), 1e-14);
  const RateNetwork soft(dimer, one, std::array{Observation{{ratio, .06}, converted + 0.2}}, {}, 85000);
  s.check("independent thermodynamic evidence changes both rates",
          soft.pair(0).log_reverse.value - std::log(3.) + 0.2 * .12 * .12 / (.03 * .03 + .12 * .12 + .06 * .06), 2e-14);
  rejects(s, "empty paired dataset", [&] { RateNetwork bad(m, {}); });
  rejects(s, "nonpositive rate reading", [&] {
    auto bad = one;
    bad[0].reverse.rate = 0;
    RateNetwork invalid(dimer, bad);
  });
  rejects(s, "unbalanced step", [&] {
    auto bad = one;
    bad[0].stoichiometry = {-1, 1};
    RateNetwork invalid(dimer, bad);
  });
  rejects<std::out_of_range>(s, "unknown kinetic pair", [&] { network.pair(3); });
}
} // namespace

int main() {
  Suite s;
  basis(s);
  balance(s);
  equilibrium(s);
  rates(s);
  return s.done();
}
