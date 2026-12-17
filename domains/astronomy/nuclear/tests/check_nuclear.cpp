// Checks of the nuclear reactions: their energies and their ways back against REACLIB's own reverse sets, what a network must
// keep, and how hydrogen and helium burn.

#include <algorithm>
#include <cmath>
#include <string_view>
#include <vector>

#include <astronomy/nuclear/network.hpp>
#include <calx/integrators/radau.hpp>
#include <calx/verification/check.hpp>

namespace an = astronomy::nuclear;
using Names = std::vector<std::string_view>;

namespace {
double off(double a, double b) { return std::fabs(a / b - 1); }
// the abundances and the energy after a time at one temperature and density
struct Burnt { std::vector<double> y; double heat = 0, neutrinos = 0; };
Burnt burn(const an::Network& net, std::vector<double> y, const an::Conditions& c, double seconds) {
  const std::size_t n = net.size();
  y.resize(n + 2, 0.0);
  calx::integrators::RadauOptions o;
  o.relative = 1e-9; o.absolute = 1e-16; o.first_step = 1e-6;
  // the energies carried along in units of 10¹⁴ J/kg
  const auto f = [&](double, const std::vector<double>& a, std::vector<double>& d) {
    std::fill(d.begin(), d.end(), 0.0);
    const auto k = net.rates(c, a);
    net.change(k, a, d);
    const auto e = net.release(k, a);
    d[n] = e.heat * 1e-14; d[n + 1] = e.neutrinos * 1e-14;
  };
  const auto r = calx::integrators::radau(f, {}, 0, y, seconds, o, [](const auto&) { return true; });
  return {{r.y.begin(), r.y.begin() + static_cast<std::ptrdiff_t>(n)}, r.y[n] * 1e14, r.y[n + 1] * 1e14};
}
}  // namespace

int main() {
  calx::verification::Suite s;
  {
    int broken = 0;
    for (const auto& r : an::reactions()) {
      int a = 0, z = 0;
      for (const auto n : r.in) a += an::nuclide(n).A, z += an::nuclide(n).Z;
      for (const auto n : r.out) a -= an::nuclide(n).A, z -= an::nuclide(n).Z;
      broken += a != 0 || (r.kind == an::Kind::strong && z != 0) || (r.kind != an::Kind::strong && std::abs(z) > 2) || (r.energy() <= 0 && r.out != Names{"n", "mg25"});  // which asks for half a MeV
    }
    s.check("every reaction keeps its baryons and, if strong, its charge, and releases energy (faults)", broken, 0.5);
    s.check("four hydrogens to helium: 26.731 MeV (MeV)", std::fabs(4e-3 * an::nuclide("p").excess - 1e-3 * an::nuclide("he4").excess - 26.7310), 1e-3, "MeV");
    s.check("three heliums to carbon: 7.275 MeV (MeV)", std::fabs(an::reaction({"he4", "he4", "he4"}, {"c12"}).energy() - 7.2748), 1e-3, "MeV");
  }
  {
    // REACLIB's own reverse sets (default2, 2025-03-30) at 1, 2 and 5 × 10⁹ K, 1/s for one nucleus
    struct Back { Names in, out; std::string_view source; double at[3]; };
    const std::vector<Back> back{{{"n", "p"}, {"d"}, "an06", {7.48192e2, 8.44567e8, 9.72906e12}},       {{"p", "d"}, {"he3"}, "de04", {1.10930e-15, 5.41199e-1, 1.25204e9}},
                                 {{"he4", "t"}, {"li7"}, "de04", {7.78825e-1, 1.12924e7, 7.74281e11}},   {{"he4", "he3"}, {"be7"}, "cd08", {1.35948e3, 3.01228e8, 2.10416e12}},
                                 {{"p", "c12"}, {"n13"}, "ls09", {1.13046e3, 9.95285e8, 4.32561e12}},    {{"he4", "c12"}, {"o16"}, "nac2", {2.66342e-31, 3.67412e-10, 9.62389e4}},
                                 {{"he4", "he4", "he4"}, {"c12"}, "fy05", {1.47418e-26, 2.89580e-7, 1.11340e5}}, {{"he4", "o16"}, {"ne20"}, "co10", {2.93348e-16, 8.29934e-2, 8.81809e7}},
                                 {{"he4", "mg24"}, {"si28"}, "st08", {2.44147e-43, 1.05388e-14, 7.15002e3}}};
    double worst = 0;
    for (const auto& b : back) {
      Names all = b.in;
      all.insert(all.end(), b.out.begin(), b.out.end());
      std::sort(all.begin(), all.end());
      all.erase(std::unique(all.begin(), all.end()), all.end());
      const an::Network net(all, [&](const an::Reaction& r) { return r.source == b.source && r.out == b.out; });
      const double t[3] = {1e9, 2e9, 5e9};
      for (int i = 0; i < 3; i++) {
        // exp(−Q/kT) feels the masses' last digits, 0.1 keV in kT = 86 keV
        const auto k = net.rates({.temperature = t[i], .density = 1e3}, std::vector<double>(net.size(), 0.0));
        worst = std::max(worst, off(k.back.at(0), b.at[i]));
      }
    }
    s.check("the ways back of nine reactions against REACLIB's reverse sets, at 1, 2 and 5 GK (relative)", worst, 0.03);
  }
  {
    // S₁₁ = 4.01 × 10⁻²⁵ MeV b, S′/S = 11.2/MeV (Adelberger et al. 2011)
    namespace pc = physis::chemistry;
    const double m = an::nuclide("p").nuclear_mass() / 2, unit = 1e-6 / physis::units::si::avogadro;
    double worst = 0;
    for (double T : {8e6, 1.2e7, 1.57e7, 2.5e7}) {
      const double ours = pc::thermal_rate([](double E) { return 4.01e-25 * pc::mega_electron_volt_barn * (1 + 11.2 * E / pc::mega_electron_volt); }, 1, 1, m, T);
      worst = std::max(worst, off(an::reaction({"p", "p"}, {"d"}, "bet+").rate(T) * unit, ours));
    }
    s.check("p + p from its S-factor through the barrier (relative)", worst, 0.02);
  }
  const an::Network sun({"n", "p", "d", "t", "he3", "he4", "li7", "be7", "b8", "c12", "c13", "n13", "n14", "n15", "o15", "o16", "o17", "f17"});
  {
    std::vector<double> y(sun.size(), 1e-4);
    y[sun.index("p")] = 0.7; y[sun.index("he4")] = 0.07; y[sun.index("n")] = 1e-9;
    const an::Conditions c{.temperature = 3e8, .density = 1e6, .screened = true};
    const auto k = sun.rates(c, y);
    std::vector<double> d(sun.size(), 0.0);
    sun.change(k, y, d);
    double size = 0;
    for (const double v : d) size = std::max(size, std::fabs(v));
    s.check("baryons are kept (relative)", std::fabs(sun.baryons(d)) / size, 1e-13);
    calx::linalg::Matrix J(sun.size());
    sun.jacobian(k, y, J);
    double worst = 0, largest = 0;
    for (std::size_t j = 0; j < sun.size(); j++) {
      const double h = 1e-5 * y[j];
      auto a = y, b = y;
      a[j] += h; b[j] -= h;
      std::vector<double> p(sun.size(), 0.0), q(sun.size(), 0.0);
      sun.change(k, a, p); sun.change(k, b, q);
      for (std::size_t i = 0; i < sun.size(); i++) { worst = std::max(worst, std::fabs((p[i] - q[i]) / (2 * h) - J(i, j)) * y[j] / size); largest = std::max(largest, std::fabs(J(i, j)) * y[j] / size); }
    }
    s.check("its derivative against differences (of the largest)", worst / largest, 1e-8);
  }
  {
    // nuclei in equilibrium: what Saha's law says of d, ³He and ⁴He stands still
    const an::Network net({"n", "p", "d", "t", "he3", "he4"}, [](const an::Reaction& r) { return r.kind == an::Kind::strong; });
    const double T = 8e9, rho = 1e7, kT = physis::units::si::boltzmann * T;
    const auto g = [&](std::string_view n) { const auto& x = an::nuclide(n); return physis::chemistry::translational_states(x.states(), x.nuclear_mass(), T) / (rho * 1e3 * physis::units::si::avogadro); };
    std::vector<double> y(6);
    y[0] = 0.02; y[1] = 0.3;
    for (std::size_t i = 2; i < 6; i++) {
      const auto& x = net.species(i);
      const double q = (x.Z * an::nuclide("p").excess + (x.A - x.Z) * an::nuclide("n").excess - x.excess) * 1e-3 * physis::chemistry::mega_electron_volt;
      y[i] = g(net.names()[i]) * std::pow(y[0] / g("n"), x.A - x.Z) * std::pow(y[1] / g("p"), x.Z) * std::exp(q / kT);
    }
    const auto k = net.rates({.temperature = T, .density = rho}, y);
    const auto n = net.runs(k, y);
    double worst = 0;
    for (std::size_t r = 0; r < n.size(); r++) {
      double f = k.on[r];
      for (const auto x : net.reaction(r).in) f *= y[net.index(x)];
      worst = std::max(worst, std::fabs(n[r]) / f);
    }
    s.check("in statistical equilibrium every reaction runs as often back (relative)", worst, 1e-11);
  }
  {
    std::vector<double> y(sun.size(), 0.0);
    y[sun.index("p")] = 0.7; y[sun.index("he4")] = 0.075;
    const double year = 3.15576e7;
    const auto b = burn(sun, y, {.temperature = 1.57e7, .density = 1.54e5, .screened = true}, 4e9 * year);
    double mass = 0;  // MeV a baryon released
    for (std::size_t i = 0; i < sun.size(); i++) mass += (y[i] - b.y[i]) * sun.species(i).excess * 1e-3;
    const double unit = 1e3 * physis::units::si::avogadro * physis::chemistry::mega_electron_volt;
    s.check("the Sun's centre for 4 × 10⁹ years: heat and neutrinos are the mass lost (relative)", off(b.heat + b.neutrinos, mass * unit), 1e-6);
    y[sun.index("p")] = 1; y[sun.index("he4")] = 0;
    const auto cool = burn(sun, y, {.temperature = 1e7, .density = 1e5}, 1e10 * year);
    s.check("by the first chain alone, at 10 million kelvin, two neutrinos of 0.267 MeV in 26.73 (share less 0.0200)", std::fabs(cool.neutrinos / (cool.heat + cool.neutrinos) - 0.0200), 5e-4);
  }
  {
    // the CNO cycle: carbon turns to nitrogen, and 1.7 MeV of 26.73 go with the neutrinos
    std::vector<double> y(sun.size(), 0.0);
    y[sun.index("p")] = 0.7; y[sun.index("he4")] = 0.07; y[sun.index("c12")] = 1e-3;
    const an::Network cycle({"p", "he4", "c12", "c13", "n13", "n14", "n15", "o15"}, [](const an::Reaction& r) { return r.in.size() < 3 && !(r.in == Names{"p", "p"}); });
    std::vector<double> z{0.7, 0.07, 1e-3, 0, 0, 0, 0, 0};
    const an::Conditions c{.temperature = 2.5e7, .density = 1e5};
    const auto b = burn(cycle, z, c, 3e13);
    s.check("nitrogen holds nearly all of the cycle's carbon (less 0.97)", std::fabs(b.y[cycle.index("n14")] / 1e-3 - 0.975), 0.02);
    const auto k = cycle.rates(c, b.y);
    const auto e = cycle.release(k, b.y);
    const auto runs = cycle.runs(k, b.y);
    double turn = 0;
    for (std::size_t r = 0; r < runs.size(); r++) if (cycle.reaction(r).in == Names{"p", "n15"} && cycle.reaction(r).out.size() == 2) turn = runs[r];
    const double per = 1e3 * physis::units::si::avogadro * physis::chemistry::mega_electron_volt * turn;
    s.check("each turn heats by 25.03 MeV (MeV)", std::fabs(e.heat / per - 25.03), 0.01, "MeV");
    const an::Reaction slow = an::reaction({"p", "n14"}, {"o15"});
    const double tau = physis::chemistry::gamow_peak(1, 7, an::nuclide("p").nuclear_mass() * an::nuclide("n14").nuclear_mass() / (an::nuclide("p").nuclear_mass() + an::nuclide("n14").nuclear_mass()), 2.5e7).tau;
    s.check("its slowest step, on nitrogen, quickens as T^{(τ − 2)/3} = T^{16.6} at 25 million kelvin", std::fabs(std::log(slow.rate(2.525e7) / slow.rate(2.475e7)) / std::log(2.525 / 2.475) - (tau - 2) / 3), 0.4);
  }
  {
    const an::Network he({"he4", "c12", "o16", "ne20"});
    const auto thin = burn(he, {0.25, 0, 0, 0}, {.temperature = 1.8e8, .density = 1e6, .screened = true}, 1e17);
    const auto dense = burn(he, {0.25, 0, 0, 0}, {.temperature = 1.8e8, .density = 1e7, .screened = true}, 1e17);
    s.check("helium becomes carbon and oxygen", std::max(std::fabs(12 * thin.y[1] + 16 * thin.y[2] - 1), std::fabs(12 * dense.y[1] + 16 * dense.y[2] - 1)), 1e-4);
    s.check("more carbon where it is denser, since three meet more often there (ratio of carbon's shares, inverted)", thin.y[1] / dense.y[1], 0.6);
  }
  return s.done();
}
