// Checks of alfven_waveguide.hpp.
//
// Declared parameters (illustrative, written from memory, to be checked): a coronal loop of 100 Mm in a field of
// 0.01 T, its corona of 10¹⁵ protons per m³ over 96 Mm between two footpoints of 2 Mm at 10¹⁷ per m³; an ITER-like
// torus (R₀ = 6.2 m, a = 2.0 m, B = 5.3 T, 10²⁰ deuterons per m³ at 10 keV), the resonant surface 0.6 m inside the
// edge and the coils 0.1 m outside it.
//
// - A uniform line-tied tube has ω_n = nπ v_A/L (the closed form), to 10⁻¹⁰.
// - The loop's line-tied eigenfrequencies, by the propagator, equal those found independently by symmetry: the even
//   and odd modes about the loop's middle, each by matching sines and cosines across one interface; to 10⁻⁹.
// - As a delay line, a uniform tube carries a traction pulse to its far end unchanged after exactly its transit time
//   (whole cells), with velocity τ/Z, and nothing arrives before.
// - In the stratified loop the first arrival comes after the rounded transit time, its amplitude relative to the
//   launched velocity the product of the two interfaces' transmission coefficients (to 10⁻¹²).
// - The crossing of the (m, n) and (m + 1, n) continua, found by root-finding on |k_∥| v_A for a declared q(r) and
//   v_A(r), lies at q = (2m + 1)/(2n) with ω = v_A/(2qR₀) (to 10⁻¹⁰), uniform v_A and not.
// - The vacuum's attenuation (r_s/r_w)^{m+1} at 0.7 reproduces the monograph's 0.343, 0.0198 and 5.58 × 10⁻⁴ for
//   m = 2, 10, 20 to their printed digits, and agrees with the field of the harmonic potential r^{−m} sin mθ
//   differentiated by finite differences, whose discrete Laplacian vanishes to the scheme's order.
// - The monograph's causal bound (a − r_s)/v_A + d_vac/c holds for the fast wave across the field and lies below
//   1 μs for the declared torus; reported.

#include <physical_computing/plasma/alfven_waveguide.hpp>

#include <calx/solvers/roots.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace physical_computing::plasma;
namespace pc = physis::continuum;

namespace {

constexpr double pi = 3.14159265358979323846;
constexpr double proton_mass = 1.67262192369e-27;    // kg, CODATA 2018
constexpr double deuteron_mass = 3.3435837724e-27;   // kg, CODATA 2018
constexpr double light_speed = 299792458.0;          // m/s
constexpr double electron_volt = 1.602176634e-19;    // J

void note(const std::string& text) { std::printf("    %s\n", text.c_str()); }

std::string str(double x) {
  char b[64];
  std::snprintf(b, sizeof b, "%.6g", x);
  return b;
}

// Roots of a smooth function on (0, w_max] by scanning and Brent.
template <class F>
std::vector<double> roots(F&& f, double w_max, int samples = 40000) {
  std::vector<double> out;
  double w0 = w_max * 1e-9, f0 = f(w0);
  for (int i = 1; i <= samples; i++) {
    const double w1 = w_max * i / double(samples), f1 = f(w1);
    if ((f0 < 0) != (f1 < 0)) out.push_back(calx::solvers::brent(f, w0, w1, 1e-14 * w_max).x);
    w0 = w1, f0 = f1;
  }
  return out;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  const double B = 0.01, n_corona = 1e15, n_foot = 1e17;
  const double rho_c = n_corona * proton_mass, rho_f = n_foot * proton_mass;
  const double L_foot = 2e6, L_corona = 96e6, L = L_corona + 2 * L_foot;

  // 1. A uniform tube.
  {
    const std::vector<double> len{L}, rho{rho_c};
    AlfvenWaveguide tube(len, rho, B);
    const double vA = pc::alfven_speed(B, rho_c);
    const auto w = tube.eigenfrequencies(10.5 * pi * vA / L);
    double worst = w.size() == 10 ? 0.0 : 1.0;
    for (std::size_t k = 0; k < w.size() && k < 10; k++) worst = std::max(worst, std::fabs(w[k] / ((k + 1) * pi * vA / L) - 1));
    s.check("uniform line-tied tube: ω_n = nπ v_A/L for n = 1..10", worst, 1e-10, "relative");
  }

  // 2. The loop: propagator against the symmetric decomposition.
  const std::vector<double> loop_len{L_foot, L_corona, L_foot}, loop_rho{rho_f, rho_c, rho_f};
  AlfvenWaveguide loop(loop_len, loop_rho, B);
  {
    const double vf = pc::alfven_speed(B, rho_f), vc = pc::alfven_speed(B, rho_c);
    const double Zf = B * std::sqrt(rho_f / pc::vacuum_permeability), Zc = B * std::sqrt(rho_c / pc::vacuum_permeability);
    const double L2 = L_corona / 2;
    auto even = [&](double w) { return Zf * std::cos(w / vf * L_foot) * std::cos(w / vc * L2) - Zc * std::sin(w / vf * L_foot) * std::sin(w / vc * L2); };
    auto odd = [&](double w) { return Zf * std::cos(w / vf * L_foot) * std::sin(w / vc * L2) + Zc * std::sin(w / vf * L_foot) * std::cos(w / vc * L2); };
    const double w_uniform = pi * vc / L, w_max = 12 * w_uniform;
    auto ref = roots(even, w_max);
    const auto o = roots(odd, w_max);
    ref.insert(ref.end(), o.begin(), o.end());
    std::sort(ref.begin(), ref.end());
    const auto w = loop.eigenfrequencies(w_max);
    double worst = w.size() == ref.size() && !w.empty() ? 0.0 : 1.0;
    for (std::size_t k = 0; k < std::min(w.size(), ref.size()); k++) worst = std::max(worst, std::fabs(w[k] / ref[k] - 1));
    s.check("loop: propagator eigenfrequencies equal the even and odd matching roots (" + std::to_string(ref.size()) + " modes)", worst, 1e-9, "relative");
    s.require("loop: dense footpoints lower the fundamental below the uniform corona's", !w.empty() && w[0] < w_uniform,
              "fundamental period " + str(2 * pi / w[0]) + " s against " + str(2 * pi / w_uniform) + " s for 100 Mm of corona; transit " + str(loop.transit_time()) + " s");
  }

  // 3. A uniform tube as a delay line.
  {
    const std::vector<double> len{L}, rho{rho_c};
    AlfvenWaveguide tube(len, rho, B);
    const double vA = pc::alfven_speed(B, rho_c), Z = B * std::sqrt(rho_c / pc::vacuum_permeability);
    const std::size_t cells = 2000;
    const double dt = L / vA / cells;
    const std::vector<double> force{1.0, 0.5, -0.25};
    const auto v = tube.delay_line(force, dt, cells + 10);
    double before = 0;
    for (std::size_t k = 0; k < cells; k++) before = std::max(before, std::fabs(v[k]));
    double err = before;
    for (std::size_t k = 0; k < force.size(); k++) err = std::max(err, std::fabs(v[cells + k] * Z / force[k] - 1));
    s.check("uniform tube: the pulse arrives unchanged after the transit time, with velocity τ/Z", err, 1e-12, "relative");
    note("rounding of the cells " + str(tube.rounding_error()));
  }

  // 4. The loop as a delay line.
  {
    const double dt = 0.005;
    const std::vector<double> force{1.0};
    const auto v = loop.delay_line(force, dt, 4000);
    std::size_t first = v.size();
    for (std::size_t k = 0; k < v.size(); k++)
      if (std::fabs(v[k]) > 0) { first = k; break; }
    pc::LayeredLattice lat(loop.segments(), dt, pc::LayeredLattice::Boundary::absorbing, pc::LayeredLattice::Boundary::absorbing);
    const std::size_t expected = lat.cells();
    const double launched = 1.0 / loop.segments()[0].impedance();
    const double ratio = first < v.size() ? v[first] / launched : 0.0;
    const bool on_time = first == expected;
    s.check("loop: the first arrival is the product of the interfaces' transmissions, at the rounded transit time",
            on_time ? std::fabs(ratio / loop.direct_transmission() - 1) : 1.0, 1e-12, "relative");
    note("arrival " + str(first * dt) + " s against the exact transit " + str(loop.transit_time()) + " s (rounding " + str(loop.rounding_error()) +
         "); ratio " + str(ratio));
  }

  // 5. The continua's crossing and the TAE frequency.
  {
    const double R0 = 6.2, a = 2.0, vA0 = 8.18e6;
    auto q = [&](double r) { return 1 + 2 * (r / a) * (r / a); };
    double worst = 0;
    {
      auto vA = [&](double) { return vA0; };
      const auto c = continuum_crossing(q, vA, 1, 1, R0, a);
      const double r_exact = a * std::sqrt((1.5 - 1) / 2);
      worst = std::max({worst, std::fabs(c.radius / r_exact - 1), std::fabs(c.omega / tae_frequency(vA0, 1, 1, R0) - 1)});
    }
    {
      auto vA = [&](double r) { return vA0 / std::sqrt(1 - 0.5 * (r / a) * (r / a)); };
      const auto c = continuum_crossing(q, vA, 2, 2, R0, a);
      const double r_exact = a * std::sqrt((1.25 - 1) / 2);
      worst = std::max({worst, std::fabs(c.radius / r_exact - 1), std::fabs(c.omega / tae_frequency(vA(r_exact), 2, 2, R0) - 1), std::fabs(c.q / 1.25 - 1)});
    }
    s.check("continua of m and m + 1 cross at q = (2m + 1)/(2n) with ω = v_A/(2qR₀), uniform v_A and not", worst, 1e-10, "relative");
  }

  // 6. The vacuum's attenuation.
  {
    const double printed[3] = {0.343, 0.0198, 5.58e-4}, unit[3] = {1e-3, 1e-4, 1e-6};
    const int modes[3] = {2, 10, 20};
    double worst_digits = 0;
    for (int k = 0; k < 3; k++) worst_digits = std::max(worst_digits, std::fabs(vacuum_attenuation(modes[k], 0.7, 1.0) - printed[k]) / unit[k]);
    s.check("(r_s/r_w)^{m+1} at 0.7 reproduces the monograph's 0.343, 0.0198 and 5.58e-4 (units of the last printed digit)", worst_digits, 1.0, "digits");
    note("0.7^3 = " + str(vacuum_attenuation(2, 0.7, 1.0)) + ", 0.7^11 = " + str(vacuum_attenuation(10, 0.7, 1.0)) + ", 0.7^21 = " + str(vacuum_attenuation(20, 0.7, 1.0)));

    // The field −∇χ of χ = r^{−m} sin mθ by central differences in Cartesian coordinates, and its Laplacian.
    double worst = 0, laplace = 0;
    for (int m : modes) {
      auto chi = [m](double x, double y) { return std::pow(std::hypot(x, y), -m) * std::sin(m * std::atan2(y, x)); };
      auto field = [&](double r, double th) {
        const double x = r * std::cos(th), y = r * std::sin(th), h = 1e-5 * r;
        const double gx = (chi(x + h, y) - chi(x - h, y)) / (2 * h), gy = (chi(x, y + h) - chi(x, y - h)) / (2 * h);
        const double c = chi(x, y), lap = (chi(x + h, y) + chi(x - h, y) + chi(x, y + h) + chi(x, y - h) - 4 * c) / (h * h);
        laplace = std::max(laplace, std::fabs(lap) / (m * m * std::pow(r, -m - 2)));
        return std::hypot(gx, gy);
      };
      const double th = 0.3;
      worst = std::max(worst, std::fabs(field(1.0, th) / field(0.7, th) / vacuum_attenuation(m, 0.7, 1.0) - 1));
    }
    s.check("the harmonic potential's field falls as (r_s/r_w)^{m+1} by finite differences", worst, 1e-6, "relative");
    s.check("its discrete Laplacian vanishes to the scheme's order (relative to m² r^{−m−2})", laplace, 1e-3, "relative");
  }

  // 7. The causal bound.
  {
    const double Bt = 5.3, n = 1e20, T_eV = 1e4, rho = n * deuteron_mass;
    const double vA = pc::alfven_speed(Bt, rho), cs = pc::sound_speed(5.0 / 3.0, 2 * n * T_eV * electron_volt, rho);
    const double across = pc::phase_speeds(vA, cs, pi / 2).fast;
    const double depth = 0.6, gap = 0.1;
    const double fast = depth / across + gap / light_speed, bound = depth / vA + gap / light_speed;
    s.require("the causal bound holds for the fast wave across the field and is below 1 μs", across >= vA && fast <= bound && bound < 1e-6,
              "v_A " + str(vA) + " m/s, fast " + str(across) + " m/s; transit " + str(fast * 1e9) + " ns ≤ bound " + str(bound * 1e9) + " ns");
  }

  return s.done();
}
