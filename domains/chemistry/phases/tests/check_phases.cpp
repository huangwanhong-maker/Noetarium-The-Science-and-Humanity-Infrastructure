#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <chemistry/phases/flash.hpp>
#include <calx/verification/check.hpp>

namespace {
using namespace chemistry::phases;
using calx::verification::Suite;
constexpr Component methane{190.564, 4599200, .01142}, ethane{305.322, 4872200, .0995};
constexpr Component propane{369.89, 4251200, .1521};
constexpr std::array equal{.5, .5};
constexpr std::array pure{1.};

template<class F> bool rejects(F operation) {
  try { operation(); } catch (const std::logic_error&) { return true; }
  return false;
}

void references(Suite& s) {
#ifdef CHEMISTRY_FIXTURES
  const std::filesystem::path directory = CHEMISTRY_FIXTURES;
#else
  const auto directory = std::filesystem::path(__FILE__).parent_path() / "fixtures";
#endif
  std::ifstream file(directory / "thermo.txt");
  const auto pair = methane_ethane();
  const PengRobinson triple({methane, ethane, propane}, {{0., .012, .018}, {.012, 0., .005}, {.018, .005, 0.}});
  double beta = 0, composition = 0, compressibility = 0, enthalpy = 0, entropy = 0;
  double log_phi = 0, fugacity = 0, residual = 0, balance = 0, equality = 0;
  std::size_t rows = 0, liquid = 0, vapor = 0, split = 0;
  bool downhill = true;
  for (std::string row; std::getline(file, row);) {
    std::istringstream numbers(row);
    auto read = [&] {
      double a;
      if (!(numbers >> a && std::isfinite(a))) throw std::runtime_error("invalid thermo fixture");
      return a;
    };
    const double n = read(), t = read(), p = read();
    if (n != 2 && n != 3) throw std::runtime_error("unknown fixture mixture");
    std::vector<double> z(static_cast<std::size_t>(n));
    for (auto& a : z) a = read();
    const double fraction = read();
    const auto& eos = n == 2 ? pair : triple;
    const auto result = eos.flash(t, p, z);
    ++rows;
    beta = std::max(beta, std::abs(result.vapor_fraction - fraction));
    if (fraction == 0) ++liquid;
    else if (fraction == 1) ++vapor;
    else ++split;
    const auto compare = [&](const std::vector<double>& x, Branch branch) {
      if (x.size() != z.size()) throw std::runtime_error("missing phase");
      for (double v : x) composition = std::max(composition, std::abs(v - read()));
      const auto phase = eos.state(t, p, x, branch);
      compressibility = std::max(compressibility, std::abs(phase.z - read()));
      enthalpy = std::max(enthalpy, std::abs(phase.residual_enthalpy - read()));
      entropy = std::max(entropy, std::abs(phase.residual_entropy - read()));
      for (double v : phase.log_phi) log_phi = std::max(log_phi, std::abs(v - read()));
      for (double v : phase.fugacity) fugacity = std::max(fugacity, std::abs(v / read() - 1));
      residual = std::max(residual, std::abs(phase.residual_enthalpy - t * phase.residual_entropy - phase.residual_gibbs));
      return phase;
    };
    State l{}, v{};
    if (fraction < 1) l = compare(result.liquid, Branch::liquid);
    if (fraction > 0) v = compare(result.vapor, Branch::vapor);
    if (fraction > 0 && fraction < 1) {
      for (std::size_t i = 0; i < z.size(); ++i) {
        const double amount = std::lerp(result.liquid[i], result.vapor[i], result.vapor_fraction);
        balance = std::max(balance, std::abs(z[i] - amount));
        equality = std::max(equality, std::abs(l.fugacity[i] / v.fugacity[i] - 1));
      }
      downhill &= l.molar_volume < v.molar_volume && result.min_tpd < 0 && result.gibbs_change < 0;
    } else if ((fraction == 0 && !result.vapor.empty()) || (fraction == 1 && !result.liquid.empty())) {
      throw std::runtime_error("unexpected additional phase");
    }
  }
  s.require("42 thermo FlashVL cases with vapor, liquid and coexistence", rows == 42 && liquid && vapor && split);
  s.check("maximum vapor fraction error vs FlashVL", beta, 2e-8);
  s.check("liquid and vapor composition vs FlashVL", composition, 2e-8);
  s.check("compressibility factors vs PRMIX", compressibility, 1e-8);
  s.check("residual enthalpies vs PRMIX", enthalpy, 1e-4, "J/mol");
  s.check("residual entropies vs PRMIX", entropy, 1e-6, "J/(mol K)");
  s.check("log fugacity coefficients vs PRMIX", log_phi, 2e-8);
  s.check("relative fugacity error vs PRMIX", fugacity, 5e-8);
  s.check("residual H − TS = G", residual, 1e-10, "J/mol");
  s.check("component material balances", balance, 1e-12);
  s.check("relative fugacity mismatch across coexisting phases", equality, 2e-10);
  s.require("negative stability trial and lower Gibbs energy in every split", downhill);
}

void saturation(Suite& s) {
  const PengRobinson fluid({methane});
  double worst = 0, coexistence = 0;
  for (double t = 100; t <= 180; t += 10) {
    // NIST Chemistry WebBook methane, Prydz & Goodwin (1972), bar.
    const double reference = 1e5 * std::pow(10., 3.9895 - 443.028 / (t - .49));
    const double sat = fluid.saturation_pressure(t, .95*reference, 1.05*reference);
    const auto l = fluid.state(t, sat, pure, Branch::liquid);
    const auto v = fluid.state(t, sat, pure, Branch::vapor);
    worst = std::max(worst, std::abs(sat/reference - 1));
    coexistence = std::max(coexistence, std::abs(l.log_phi[0] - v.log_phi[0]));
  }
  s.check("methane saturation pressure vs NIST, worst relative error at 100–180 K", worst, .02);
  s.check("pure liquid and vapor fugacities agree at saturation", coexistence, 1e-12);
  constexpr double dt = .001;
  const auto pressure = [&](double t) { return fluid.saturation_pressure(t, 9e5, 1.2e6); };
  const double p = pressure(150), dp = (pressure(150 + dt) - pressure(150 - dt)) / (2 * dt);
  const auto l = fluid.state(150, p, pure, Branch::liquid), v = fluid.state(150, p, pure, Branch::vapor);
  const double slope = (v.residual_enthalpy - l.residual_enthalpy) / (150 * (v.molar_volume - l.molar_volume));
  s.check("Clapeyron slope from latent heat vs finite differences", slope/dp - 1, 1e-8);
  s.require("stable root switches across saturation", fluid.flash(150, .98*p, pure).vapor_fraction == 1 &&
                                                      fluid.flash(150, 1.02*p, pure).vapor_fraction == 0);
  s.require("pure saturation cannot determine quality", rejects([&]{ fluid.flash(150, p, pure); }));
}

void identities(Suite& s) {
  s.check("binary Rachford–Rice closed form", rachford_rice(equal, std::array{2., .5}) - .5, 1e-14);
  s.check("textbook ternary Rachford–Rice", rachford_rice(std::array{.5,.3,.2}, std::array{1.685,.742,.532}) -
          .69073026277385, 1e-12);
  s.require("Rachford–Rice single-phase endpoints", rachford_rice(equal, std::array{.5, .7}) == 0 &&
                                                      rachford_rice(equal, std::array{2., 1.1}) == 1);
  const auto pair = methane_ethane();
  const auto one = pair.state(300, 1., equal);
  s.check("low-pressure compressibility approaches unity", one.z - 1, 1e-6);
  s.check("low-pressure fugacity approaches partial pressure", one.fugacity[0] - .5, 1e-6, "Pa");
  const auto shift = [&](double dx) {
    return (1 + dx) * pair.state(285, 1e6, std::array{.5 + dx, .5}).residual_gibbs;
  };
  const double partial = (shift(1e-5) - shift(-1e-5)) / 2e-5;
  s.check("partial molar excess over ideal from total residual Gibbs derivative",
          partial / (gas_constant * 285) - pair.state(285, 1e6, equal).log_phi[0], 1e-9);
  const auto middle = pair.flash(220, 2e6, equal);
  const auto swapped = PengRobinson({ethane, methane}).flash(220, 2e6, std::array{4., 4.});
  s.check("permutation and mole scale invariance", middle.vapor_fraction - swapped.vapor_fraction, 1e-10);
  const auto missing = PengRobinson({methane, ethane, propane}).flash(220, 2e6, std::array{.5, .5, 0.});
  s.check("spectator at zero abundance", missing.vapor_fraction - middle.vapor_fraction, 1e-11);
  s.require("zero feed fraction stays zero", missing.liquid[2] == 0 && missing.vapor[2] == 0);
  double previous = 1.;
  bool monotone = true;
  for (int i = 0; i <= 230; ++i) {
    const auto r = pair.flash(220, (400000 + 20000*i), equal);
    monotone &= r.vapor_fraction <= previous;
    previous = r.vapor_fraction;
  }
  s.require("equimolar methane–ethane at 220 K crosses the dome monotonically", monotone && previous == 0);
}

void invalid(Suite& s) {
  const auto pair = methane_ethane();
  s.require("reject invalid critical properties", rejects([]{ PengRobinson invalid({{0., 1., 0.}}); }));
  s.require("reject asymmetric interaction", rejects([]{ PengRobinson invalid({methane, ethane}, {{0,.1},{.2,0}}); }));
  s.require("reject mismatched feed", rejects([&]{ pair.flash(220, 1e6, pure); }));
  s.require("reject negative mole amount", rejects([&]{ pair.flash(220, 1e6, std::array{1., -.1}); }));
  s.require("reject zero feed", rejects([&]{ pair.flash(220, 1e6, std::array{0., 0.}); }));
  s.require("reject invalid pressure", rejects([&]{ pair.state(220, -1, equal); }));
  s.require("reject nonfinite temperature", rejects([&]{ pair.state(std::numeric_limits<double>::infinity(), 1e6, equal); }));
  s.require("reject undetermined phase fraction", rejects([]{ rachford_rice(equal, std::array{1.,1.}); }));
  s.require("reject invalid K", rejects([]{ rachford_rice(equal, std::array{0., 1.}); }));
  s.require("reject saturation of mixture", rejects([&]{ pair.saturation_pressure(150, 9e5, 1.2e6); }));
}
}  // namespace

int main() {
  Suite s;
  references(s);
  saturation(s);
  identities(s);
  invalid(s);
  return s.done();
}
