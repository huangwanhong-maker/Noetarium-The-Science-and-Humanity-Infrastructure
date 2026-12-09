// Checks of seismic_reservoir.hpp.
//
// - An independent method: the trace synthesised by the propagator and one FFT equals, at the surface, the exact
//   Goupillaud lattice's impulse train (physis::continuum::LayeredLattice) convolved with the Ricker wavelet, for the
//   EC10 column rounded to whole lattice steps of 0.5 ms (1e−9 of the trace's peak over 1.1 s; the lattice is exact
//   for the rounded column, the FFT exact up to its wrap-around after 82 s).
// - A closed form: over a homogeneous half-space the velocity at depth d per unit surface traction is e^{iωd/c}/Z
//   (1e−12 relative at five frequencies); and at d = 0 the receiver's transfer is physis's surface velocity per
//   unit traction for the EC10 column (1e−12 relative).
// - The causal time of the fracture zone at the receiver is the closed form 2(600/2200 + 600/3100) − 100/2200 s,
//   0.8871 s as the chapter states (1e−12).
// - Causality: the EC10 perturbation (θ = −0.0846) leaves the direct window (t < 0.3 s) unchanged to 1e−12 of the
//   trace's peak; the change first exceeds 1e−6 of the peak after t₀ + 0.8871 s − 0.15 s, the 0.15 s being the
//   Ricker's Gaussian reach at that level (it is 0.0986 s).
// - The chapter's reflection coefficients at uniform density: R₂₃ goes from 0.0877 to 0.1314 and R₃₄ from −0.1875
//   to −0.2298 (closed forms (c_a − c_b)/(c_a + c_b), to the chapter's four decimals); at uniform modulus, the law
//   the engine's scheme u_tt = c²u_zz integrates (the perturbation then made at fixed modulus), each is the negative
//   of its value at uniform density (1e−15).
// - The linear readout's error: the matched filter on θ g + η, with g the exact Jacobian of the coda and θ, η drawn
//   from calx's keyed streams, has the mean square error σ_θ²/(1 + σ_θ²‖g‖²/σ_η²) (5% over 20000 draws, the
//   estimator's sampling error being 1%).
// - Linearity in θ: the remainder ‖u(θ) − u(0) − θ g‖ on the coda quadruples when θ doubles from 10⁻³ to 2 × 10⁻³
//   (4 within 10%: a second-order remainder); at the monograph's θ = −0.0846 it stays below 10% of ‖θ g‖ within the
//   EC10 record, which ends (1.1 s) before the fracture zone's first internal reverberation (1.469 s): the chapter's
//   phase inversion on the first internal bounce is not in the record its suite reads.
// - The task with its baselines (tyche::learning): a ridge readout of θ from noisy coda samples, trained on 300
//   shots and tested on 100, beats a readout of the direct window and a tapped delay line on the source (each with
//   held-out NRMSE above 0.9), and its squared NRMSE does not fall below 0.7 of the linear bound (the test set's
//   sampling error).

#include <physical_computing/geophysical/seismic_reservoir.hpp>

#include <calx/linalg/rectangular.hpp>
#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>
#include <tyche/learning/readout.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <string>
#include <vector>

using namespace physical_computing::geophysical;
using physis::continuum::Layer;

namespace {

double peak(const std::vector<double>& u) {
  double m = 0;
  for (double x : u) m = std::max(m, std::fabs(x));
  return m;
}

std::string str(double x) {
  char b[64];
  std::snprintf(b, sizeof b, "%.6g", x);
  return b;
}

}  // namespace

int main() {
  calx::verification::Suite s;
  const double theta_ec10 = -220.0 / 2600.0;
  const std::size_t samples = 220, split = 60;

  // The FFT synthesis against the exact lattice.
  {
    const auto c = ec10_column(Densities::declared, 0.0);
    const double dtl = 5e-4;
    physis::continuum::LayeredLattice lat(c.strata, dtl);
    Column r = c;
    r.strata = lat.rounded_stack();
    r.half_space_density = r.strata.back().density, r.half_space_speed = r.strata.back().speed;
    const SeismicReservoir m(r);
    const auto v = m.trace(0, samples, false);
    const auto train = physis::continuum::LayeredLattice::impulse_response(r.strata, dtl, 3200);
    double worst = 0;
    for (std::size_t j = 0; j < samples; j++) {
      const double t = double(j) * m.step();
      double sum = 0;
      for (std::size_t n = 0; n < train.size(); n++) sum += train[n] * m.ricker(t - double(n) * dtl);
      worst = std::max(worst, std::fabs(sum - v[j]));
    }
    s.check("FFT synthesis against the exact lattice convolved with the Ricker (of the peak)", worst / peak(v), 1e-9);
  }

  // Closed forms of the receiver's transfer.
  {
    Column h;
    h.strata = {Layer{600.0, 2500.0, 3000.0}};
    h.half_space_density = 2500.0, h.half_space_speed = 3000.0, h.sensitive = 0, h.receiver_depth = 230.0;
    const SeismicReservoir m(h);
    double worst = 0;
    for (double om : {3.0, 20.0, 75.0, 150.0, 400.0}) {
      const auto closed = std::polar(1.0, om * 230.0 / 3000.0) / (2500.0 * 3000.0);
      worst = std::max(worst, std::abs(m.velocity_transfer(om) - closed) / std::abs(closed));
    }
    const auto c0 = ec10_column(Densities::declared, 0.0);
    const SeismicReservoir m0(c0);
    for (double om : {3.0, 20.0, 75.0, 150.0}) {
      const auto ref = physis::continuum::surface_velocity_per_traction(c0.strata, c0.half_space_density * c0.half_space_speed, om);
      worst = std::max(worst, std::abs(m0.velocity_transfer(om) - ref) / std::abs(ref));
    }
    s.check("receiver transfer: e^{iωd/c}/Z over a half-space, physis's at the surface (relative)", worst, 1e-12);
  }

  const SeismicReservoir ec10(ec10_column(Densities::uniform_modulus));
  s.check("causal time of the fracture zone at the receiver: 0.8871 s (s)", ec10.causal_time() - (2 * (600.0 / 2200 + 600.0 / 3100) - 100.0 / 2200), 1e-12, "s");

  // Causality and the monograph's coda change, on the engine's own law (uniform modulus).
  {
    const auto a = ec10.trace(0, samples), b = ec10.trace(theta_ec10, samples);
    const double p = peak(a);
    double direct = 0;
    for (std::size_t j = 0; j < split; j++) direct = std::max(direct, std::fabs(b[j] - a[j]));
    std::size_t first = samples;
    for (std::size_t j = 0; j < samples; j++)
      if (std::fabs(b[j] - a[j]) > 1e-6 * p) {
        first = j;
        break;
      }
    const double t_first = double(first) * ec10.step(), t_arrival = 0.12 + ec10.causal_time();
    s.check("causality: the direct window is unchanged by the fracture zone (of the peak)", direct / p, 1e-12);
    s.require("causality: the change first exceeds 1e−6 of the peak after t₀ + 0.8871 − 0.15 s", first < samples && t_first >= t_arrival - 0.15,
              "first at " + str(t_first) + " s; coda change δ = " + str(ec10.relative_change(theta_ec10, split, samples)) + " (the monograph's 0.078713)");
  }

  // The chapter's reflection coefficients.
  {
    auto R = [](const Column& c, std::size_t i, double c3) {
      const auto st = SeismicReservoir(c).stack(c3 / 2600.0 - 1);
      return physis::continuum::interface_reflection(st[i].impedance(), st[i + 1].impedance());
    };
    const auto u = ec10_column(Densities::uniform_density), mu = ec10_column(Densities::uniform_modulus);
    const double r23 = R(u, 1, 2600), r23p = R(u, 1, 2380), r34 = R(u, 2, 2600), r34p = R(u, 2, 2380);
    const bool chapter = std::fabs(r23 - 0.0877) < 5e-5 && std::fabs(r23p - 0.1314) < 5e-5 && std::fabs(r34 + 0.1875) < 5e-5 && std::fabs(r34p + 0.2298) < 5e-5;
    const bool reversed = std::fabs(R(mu, 1, 2600) + r23) < 1e-15 && std::fabs(R(mu, 1, 2380) + r23p) < 1e-15 && std::fabs(R(mu, 2, 2600) + r34) < 1e-15 &&
                          std::fabs(R(mu, 2, 2380) + r34p) < 1e-15;
    s.require("R₂₃ 0.0877 → 0.1314 and R₃₄ −0.1875 → −0.2298 at uniform density; reversed at uniform modulus", chapter && reversed,
              "R₂₃ = " + str(r23) + " → " + str(r23p) + "; at uniform modulus " + str(R(mu, 1, 2600)) + " → " + str(R(mu, 1, 2380)));
  }

  // The linear readout's error, and linearity.
  const auto g = ec10.jacobian(0, samples);
  double g2 = 0;
  for (std::size_t j = split; j < samples; j++) g2 += g[j] * g[j];
  {
    const double st = 0.01, se = std::sqrt(st * st * g2 / 99.0);  // a bound of Γ = 100
    const double s2 = st * st, bound = s2 / (1 + s2 * g2 / (se * se));
    calx::random::Stream rng(20261209, 10, 1, 0);
    double mse = 0;
    const int draws = 20000;
    for (int k = 0; k < draws; k++) {
      const double th = st * rng.normal();
      double est = 0;
      for (std::size_t j = split; j < samples; j++) est += g[j] * (th * g[j] + se * rng.normal());
      est *= s2 / (se * se + s2 * g2);
      mse += (est - th) * (est - th);
    }
    mse /= draws;
    s.check("matched filter on θg + η: the LMMSE error σ_θ²/(1 + σ_θ²‖g‖²/σ_η²) (relative)", mse / bound - 1, 0.05);
  }
  {
    const auto u0 = ec10.trace(0, samples);
    auto remainder = [&](double th) {
      const auto u = ec10.trace(th, samples);
      double r = 0, lin = 0;
      for (std::size_t j = split; j < samples; j++) {
        const double d = u[j] - u0[j] - th * g[j];
        r += d * d, lin += th * th * g[j] * g[j];
      }
      return std::array<double, 2>{std::sqrt(r), std::sqrt(lin)};
    };
    const auto r1 = remainder(1e-3), r2 = remainder(2e-3), rb = remainder(theta_ec10);
    s.check("linearity: the remainder quadruples from θ = 1e−3 to 2e−3 (ratio − 4)", r2[0] / r1[0] - 4, 0.4);
    // The EC10 record ends at 1.1 s, before the fracture zone's first internal reverberation (t₀ + 0.8871 + 0.4615 s).
    const double reverb = 0.12 + ec10.causal_time() + 2 * 600.0 / 2600.0;
    s.require("within the EC10 record the response to θ = −0.0846 is nearly linear; its first internal bounce comes after it",
              rb[0] / rb[1] < 0.1 && reverb > double(samples) * ec10.step(),
              "remainder / ‖θg‖ = " + str(rb[0] / rb[1]) + "; secant δ/|θ| against tangent ‖g‖/‖u‖: " +
                  str(ec10.relative_change(theta_ec10, split, samples) / std::fabs(theta_ec10)) + " against " + str(std::sqrt(g2) / [&] {
                    double n = 0;
                    for (std::size_t j = split; j < samples; j++) n += u0[j] * u0[j];
                    return std::sqrt(n);
                  }()));
  }

  // The task beside its baselines.
  {
    const std::size_t shots = 400, train = 300, coda = samples - split;
    const double st = 0.01;
    const double se = std::sqrt((st * st / 3) * g2 / 99.0);  // the linear bound's Γ = 100 for the uniform prior
    calx::random::Stream rng(20261209, 10, 2, 0);
    calx::linalg::Rectangular Xc(shots, coda), Xd(shots, split);
    std::vector<double> y(shots), src(shots);
    for (std::size_t k = 0; k < shots; k++) {
      y[k] = rng.uniform(-st, st);
      const auto u = ec10.trace(y[k], samples);
      for (std::size_t j = 0; j < samples; j++) {
        const double v = u[j] + se * rng.normal();
        if (j < split) Xd(k, j) = v;
        else Xc(k, j - split) = v;
      }
      src[k] = ec10.ricker(0.12);  // the source is the same for every shot
    }
    const tyche::learning::Split sp{0, train};
    const double ridge = se * se / (st * st / 3);
    const double e_coda = tyche::learning::readout_error(Xc, y, sp, ridge);
    const double e_direct = tyche::learning::readout_error(Xd, y, sp, ridge);
    const double e_delay = tyche::learning::readout_error(tyche::learning::tapped_delay(src, 4), y, sp, ridge);
    const double bound = 1 / 100.0;
    s.require("θ read from the coda beats the direct window and a delay line on the source; not below 0.7 of the bound",
              e_direct > 0.9 && e_delay > 0.9 && e_coda < e_direct && e_coda < e_delay && e_coda * e_coda > 0.7 * bound,
              "held-out NRMSE: coda " + str(e_coda) + ", direct " + str(e_direct) + ", delay line " + str(e_delay) + "; linear bound " + str(std::sqrt(bound)));
  }

  return s.done();
}
