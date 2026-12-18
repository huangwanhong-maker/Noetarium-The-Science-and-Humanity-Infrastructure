#include <chemistry/electrochemistry/cell.hpp>
#include <chemistry/solutions/aqueous.hpp>
#include <calx/verification/check.hpp>
#include <numbers>
using namespace chemistry::electrochemistry;
int main() {
  calx::verification::Suite s;
  double t = 298.15, vt = thermal_voltage(t, 1);
  auto cell = nernst(1.10, 0, t, 2);
  s.check("standard cell energy", cell.gibbs / 1000 + 212.268, .002);
  s.check("equilibrium has no emf", nernst(1.1, cell.log_equilibrium, t, 2).potential, 1e-12);
  s.check("concentration cell", nernst(0, -std::log(10.), t, 1).potential - .05915935, 1e-8);
  auto liquid = chemistry::solutions::speciate({});
  s.check("unit gas activity hydrogen half-cell", nernst(0, 2 * std::log(10.) * liquid.ph, t, 2).potential + .414115,
          .00001);
  s.check("zero overpotential", butler_volmer(0, 5, .3, t), 1e-16);
  s.check("symmetric kinetics", butler_volmer(.03, 5, .5, t) - 10 * std::sinh(.015 / vt), 1e-12);
  s.check("linear response", butler_volmer(1e-11, 1, .45, t) / 1e-11 - 1 / vt, 1e-7);
  for (double eta : {-1., 1.}) {
    double j = butler_volmer(eta, 2, .42, t, 1, .04);
    s.check("implicit solution resistance", j - butler_volmer(eta - .04 * j, 2, .42, t), 1e-10);
    s.require("passive current", j * eta > 0 && std::abs(j) < 25);
  }
  const double D = 1.e-9;
  Electrode e{0, D, 1};
  auto step = voltammetry(e, std::vector<double>(2000, -1.), .0005, .0004, 800);
  s.check("Cottrell diffusion after one second", step.back() / (-faraday * std::sqrt(D / std::numbers::pi)) - 1, .001);
  auto scan = [&](int n, int depth) {
    std::vector<double> v;
    for (int i = 0; i <= 2 * n; ++i)
      v.push_back(.4 - .8 * std::min(i, 2 * n - i) / n);
    auto j = voltammetry(e, v, 8. / n, .001, depth);
    const auto [a, b] = std::minmax_element(j.begin(), j.end());
    s.check("reversible peak separation", v[b - j.begin()] - v[a - j.begin()] - .057, .003);
    return -*a / (faraday * std::sqrt(D * .1 / vt));
  };
  double coarse = scan(1000, 400), fine = scan(4000, 1200);
  s.check("Randles-Sevcik peak constant", fine - .4463, .002);
  s.require("space and time refinement improve peak", std::abs(fine - .4463) < std::abs(coarse - .4463));
  auto refuses = [](auto f) {
    try {
      f();
      return false;
    } catch (const std::exception&) {
      return true;
    }
  };
  s.require("no electrons", refuses([&] { nernst(1, 0, t, 0); }));
  s.require("nonphysical transfer coefficient", refuses([&] { butler_volmer(1, 1, 1.1, t); }));
  s.require("step sign", refuses([&] { voltammetry(e, std::vector<double>{0, 1}, -.01, .01, 100); }));
  s.check("large resistance voltage balance", butler_volmer(.5, 1, .5, t, 1, 1e35) * 1e35 - .5, 1e-12);
  return s.done();
}
