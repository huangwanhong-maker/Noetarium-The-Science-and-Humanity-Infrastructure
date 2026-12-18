#include <chemistry/phases/activity.hpp>
#include <calx/verification/check.hpp>

#include <iomanip>
#include <string>

using namespace chemistry::phases::liquid;
using calx::verification::Suite;

namespace {
Parameters<3> interactions() {
  Parameters<3> p{};
  p[0][1] = {-.3, 110, .03, .001};
  p[0][2] = {.2, -130, -.01, .002};
  p[1][0] = {.8, 230, -.05, -.001};
  p[1][2] = {.1, 160, .04, -.002};
  p[2][0] = {-.7, -210, .08, .003};
  p[2][1] = {.3, -140, .01, -.001};
  return p;
}
Nrtl<3> nrtl() {
  Nrtl<3> m;
  m.tau = interactions();
  for (std::size_t i = 0; i < 3; ++i)
    for (std::size_t j = 0; j < i; ++j)
      m.alpha[i][j] = m.alpha[j][i] = {.2, 0, 0, .0002};
  return m;
}
Wilson<3> wilson() { return {interactions()}; }
Uniquac<3> uniquac() { return {{2., .9, 1.3}, {1.8, 1.2, 1.5}, interactions()}; }

void print(const Properties<3>& p) {
  std::cout << std::setprecision(17) << p.gibbs << ' ' << p.enthalpy << ' ' << p.entropy << ' ' << p.heat_capacity;
  for (double v : p.log_gamma)
    std::cout << ' ' << v;
  for (double v : p.partial_enthalpy)
    std::cout << ' ' << v;
  for (auto& row : p.derivatives)
    for (double v : row)
      std::cout << ' ' << v;
  std::cout << '\n';
}
int reference() {
  double t;
  std::array<double, 3> x;
  while (std::cin >> t >> x[0] >> x[1] >> x[2]) {
    print(evaluate(nrtl(), t, x));
    print(evaluate(wilson(), t, x));
    print(evaluate(uniquac(), t, x));
  }
  return std::cin.eof() ? 0 : 1;
}

template <class Model> void checks(Suite& s, const Model& model, const std::string& name) {
  using Amounts = std::array<double, 3>;
  const double T = 314.5, h = 1e-5, d = .005;
  for (auto x : {Amounts{.2, .3, .5}, Amounts{.01, .98, .01}, Amounts{.499, .001, .5}}) {
    auto state = evaluate(model, T, x);
    auto hot = evaluate(model, T + d, x), cold = evaluate(model, T - d, x);
    double g = 0, H = 0, err = 0;
    for (std::size_t i = 0; i < 3; ++i) {
      g += x[i] * state.log_gamma[i];
      H += x[i] * state.partial_enthalpy[i];
      auto up = x, down = x;
      up[i] += h;
      down[i] -= h;
      auto hi = evaluate(model, T, up), lo = evaluate(model, T, down);
      s.check(name + " excess chemical potential",
              ((1 + h) * hi.reduced_excess - (1 - h) * lo.reduced_excess) / (2 * h) - state.log_gamma[i], 3e-9);
      s.check(name + " excess partial enthalpy",
              -R * T * T * (hot.log_gamma[i] - cold.log_gamma[i]) / (2 * d) - state.partial_enthalpy[i], 2e-5);
      double gd = 0;
      for (std::size_t j = 0; j < 3; ++j) {
        const double v = state.derivatives[i][j];
        gd += x[j] * v;
        err = std::max(err, std::abs(v - (hi.log_gamma[j] - lo.log_gamma[j]) / (2 * h)));
        err = std::max(err, std::abs(v - state.derivatives[j][i]));
      }
      s.check(name + " Gibbs-Duhem", gd, 8e-14);
    }
    s.check(name + " derivative symmetry and independent differences", err, 3e-8);
    s.check(name + " Euler", g - state.reduced_excess, 1e-14);
    s.check(name + " partial sum", H - state.enthalpy, 1e-10);
    s.check(name + " Legendre identity", state.gibbs - state.enthalpy + T * state.entropy, 1e-10);
    s.check(name + " excess heat capacity", state.heat_capacity - (hot.enthalpy - cold.enthalpy) / (2 * d), 3e-8);
    s.check(name + " excess entropy", state.entropy + (hot.gibbs - cold.gibbs) / (2 * d), 1e-8);
    auto gas = bubble(state, {21000, 34000, 41000});
    s.check(name + " bubble normalization", gas.vapor[0] + gas.vapor[1] + gas.vapor[2] - 1, 1e-14);
    s.check(name + " modified Raoult", gas.vapor[1] * gas.pressure - 34000 * x[1] * std::exp(state.log_gamma[1]), 1e-9);
    for (auto& f : x)
      f *= 1e250;
    s.check(name + " large amounts", evaluate(model, T, x).reduced_excess - state.reduced_excess, 1e-14);
  }
  for (std::size_t i = 0; i < 3; ++i) {
    Amounts x{};
    x[i] = 1;
    auto pure = evaluate(model, T, x);
    s.check(name + " pure Gibbs", pure.gibbs, 2e-12);
    s.check(name + " pure activity", pure.log_gamma[i], 1e-14);
    const auto j = (i + 1) % 3;
    x[j] = 1e-10;
    s.check(name + " limiting log gamma", pure.log_gamma[j] - evaluate(model, T, x).log_gamma[j], 2e-9);
  }
}
} // namespace

int main(int argc, char** argv) {
  if (argc == 2 && std::string(argv[1]) == "--reference") return reference();
  Suite s;
  checks(s, nrtl(), "NRTL");
  checks(s, wilson(), "Wilson");
  checks(s, uniquac(), "UNIQUAC");
  constexpr double T = 298;
  Margules m{{.2, 150}, {.6, -300}};
  auto binary = evaluate(m, T, {3, 7});
  s.check("Margules energy", binary.reduced_excess - .21 * (.7 * m.first(T) + .3 * m.second(T)), 1e-15);
  s.check("Margules first solute", evaluate(m, T, {0, 1}).log_gamma[0] - m.first(T), 1e-15);
  s.check("Margules second solute", evaluate(m, T, {1, 0}).log_gamma[1] - m.second(T), 1e-15);
  s.check("Margules enthalpy", binary.enthalpy - R * .21 * (.7 * 150 - .3 * 300), 1e-12);
  s.check("Margules heat capacity", binary.heat_capacity, 1e-13);
  auto ideal = evaluate(Wilson<2>{}, T, {1, 1});
  auto vapor = bubble(ideal, {30000, 10000});
  s.check("ideal mixing", ideal.reduced_mixing + std::log(2.), 1e-14);
  s.check("ideal bubble pressure", vapor.pressure - 20000, 1e-10);
  s.check("ideal vapor fraction", vapor.vapor[0] - .75, 1e-14);
  auto trace = bubble(evaluate(m, T, {0, 1}), {1e40, 777});
  s.check("absent volatile", trace.pressure - 777, 1e-10);
  s.require("absent component", trace.vapor[0] == 0);
  auto rejects = [&](std::string name, auto f) {
    try {
      f();
      s.require(name, false);
    } catch (const std::invalid_argument&) {
      s.require(name, true);
    } catch (const std::overflow_error&) {
      s.require(name, true);
    }
  };
  rejects("negative amount", [&] { evaluate(m, T, {-1, 2}); });
  rejects("empty liquid", [&] { evaluate(m, T, {0, 0}); });
  rejects("nonfinite temperature", [&] { evaluate(m, NAN, {1, 2}); });
  rejects("absolute zero", [&] { evaluate(m, 0, {1, 2}); });
  rejects("zero vapor pressure", [&] { bubble(ideal, {1, 0}); });
  rejects("invalid fractions", [&] {
    auto bad = ideal;
    bad.fractions[0] = .2;
    bubble(bad, {1, 2});
  });
  rejects("nonzero diagonal", [&] {
    auto bad = nrtl();
    bad.tau[0][0].a = .1;
    evaluate(bad, T, {1, 2, 3});
  });
  rejects("negative alpha", [&] {
    auto bad = nrtl();
    bad.alpha[1][0].a = -1;
    evaluate(bad, T, {1, 2, 3});
  });
  rejects("overflowed activity", [&] {
    auto bad = wilson();
    bad.log_lambda[1][2].a = 10000;
    evaluate(bad, T, {1, 2, 3});
  });
  rejects("zero area", [&] {
    auto bad = uniquac();
    bad.q[0] = 0;
    evaluate(bad, T, {1, 2, 3});
  });
  return s.done();
}
