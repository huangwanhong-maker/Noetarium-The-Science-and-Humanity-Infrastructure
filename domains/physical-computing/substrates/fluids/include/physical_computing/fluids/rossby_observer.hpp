// A Rossby-wave co-computer under sparse observation: a model of the atmosphere's large-scale flow, run beside the
// truth and relaxed towards it at a few stations (nudging), against a static interpolation of the same stations
// (substrates/fluids/README.md; _additions-monograph-fluids.md).
//
// The scheme. The monograph's chapter 21 (atmospheric Rossby and convective co-computation) and its EC3 suite treat
// a physical model of the flow as a co-processor of sparse sensors: the model carries the dynamics between stations,
// the stations correct it. Here the flow is a perturbation of potential vorticity q on a periodic zonal line (or on a
// β-plane) obeying the equivalent-barotropic vorticity equation, physis's BarotropicVorticity, and the observer is a
// copy of it whose tendency gains −G m(x)(q − y), m the stations' indicator and y the observations (Hoke and Anthes
// 1976). The baseline is the periodic linear interpolation of the observations at the same instant, which knows no
// dynamics. EC3's setting is the default: 64 points on a line of length 2π, U = 1.2, β = 2.5, k_d² = 1.5, r = 0.08,
// a step of 0.02, G = 8, the truth started in modes 2, 4 and 7 with the engine's amplitudes and the observer in
// mode 2 alone, errors averaged from step 150 to step 300.
//
// What may differ from the truth, each switchable: the model's β (a fraction `beta_error` off, a model error), and
// noise on every observation (`sensor_noise`, from calx's keyed streams). Without either the experiment is an
// identical twin, the observer's error then decays exponentially at the rates of the alias blocks
// (BarotropicVorticity::nudging_decay_rate), and its ratio to the interpolation's grows without bound with the
// averaging window: a ratio from a perfect-model twin measures the window as much as the method.
//
// The truth here is the equivalent-barotropic equation itself: on a line it is linear (the Jacobian vanishes), so the
// cubic "triad" term of the monograph's engine, which is not part of that equation, is not included; the time step
// is the classical Runge–Kutta method rather than the engine's semi-implicit Euler.
//
// Limits: one layer, a periodic line (stations every `stride` points from point 0; a two-dimensional plane is
// BarotropicVorticity's, without an interpolation baseline here), observations interpolated linearly in time across a
// step (an O(h²) error that leaves a floor of the order of (h²/8) ω² |q| under a perfect model), white sensor noise.
//
// Checks: substrates/fluids/tests/check_rossby_observer.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <stdexcept>
#include <utility>
#include <vector>

#include <calx/random/stream.hpp>

#include <physis/continuum/barotropic.hpp>

#include <physical_computing/fluids/fluid.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::fluids {

class RossbyObserver {
 public:
  using Model = physis::continuum::BarotropicVorticity;

  struct Parameters {
    Model::Parameters truth;     // the truth's dynamics (EC3 by default)
    double beta_error = 0;       // the model's β is truth.beta (1 + beta_error)
    double gain = 8;             // G, per unit time (EC3)
    std::size_t stride = 16;     // a station every `stride` points (EC3 sweeps 16, 8, 4, 2)
    double sensor_noise = 0;     // σ added to each observation, in units of q
    std::uint64_t seed = 0;
    Parameters() {
      truth.nx = 64, truth.ny = 1, truth.lx = 2 * std::numbers::pi;
      truth.U = 1.2, truth.beta = 2.5, truth.deformation = std::sqrt(1.5), truth.damping = 0.08, truth.step = 0.02;
    }
  };

  RossbyObserver() : RossbyObserver(Parameters{}) {}
  explicit RossbyObserver(Parameters p) : p_(std::move(p)) {
    if (p_.truth.ny != 1) throw std::invalid_argument("physical_computing::fluids::RossbyObserver: a periodic line (ny = 1)");
    if (p_.stride == 0 || p_.truth.nx % p_.stride != 0) throw std::invalid_argument("physical_computing::fluids::RossbyObserver: a stride that divides the line");
    if (!(p_.gain >= 0) || !(p_.sensor_noise >= 0)) throw std::invalid_argument("physical_computing::fluids::RossbyObserver: a non-negative gain and noise");
  }

  const Parameters& parameters() const { return p_; }
  Model::Parameters model_parameters() const {
    auto m = p_.truth;
    m.beta *= 1 + p_.beta_error;
    return m;
  }

  // A real field from complex amplitudes of Fourier modes, in numpy's irfft convention (q_j = (2/N) Re Σ X_k e^{2πikj/N}).
  static std::vector<double> modes(std::size_t n, const std::vector<std::pair<std::size_t, std::complex<double>>>& amplitudes) {
    std::vector<double> q(n, 0.0);
    for (const auto& [k, a] : amplitudes)
      for (std::size_t j = 0; j < n; j++) q[j] += 2.0 / static_cast<double>(n) * (a * std::polar(1.0, 2 * std::numbers::pi * static_cast<double>(k * j) / static_cast<double>(n))).real();
    return q;
  }
  // EC3's truth at the start, and its observer's first guess.
  static std::vector<double> ec3_truth(std::size_t n = 64) { return modes(n, {{2, {1.5, 0.4}}, {4, {-0.9, 0.7}}, {7, {0.5, -0.3}}}); }
  static std::vector<double> ec3_first_guess(std::size_t n = 64) { return modes(n, {{2, {0.3, -0.5}}}); }

  // Periodic linear interpolation onto the whole line of values at points 0, s, 2s, ….
  static std::vector<double> interpolate(const std::vector<double>& at_stations, std::size_t stride, std::size_t n) {
    if (stride == 0 || n % stride != 0 || at_stations.size() != n / stride) throw std::invalid_argument("physical_computing::fluids::RossbyObserver::interpolate: one value per station");
    std::vector<double> out(n);
    const std::size_t m = at_stations.size();
    for (std::size_t j = 0; j < n; j++) {
      const std::size_t a = j / stride, b = (a + 1) % m;
      const double s = static_cast<double>(j % stride) / static_cast<double>(stride);
      out[j] = (1 - s) * at_stations[a] + s * at_stations[b];
    }
    return out;
  }

  struct Result {
    std::vector<double> observer_error, interpolation_error;  // the RMS error over the line at each step
    double truth_rms = 0;                                      // over the window
    double observer = 0, interpolation = 0;                    // mean RMS error over the window / truth_rms (EC3's NRMSE)
    double ratio() const { return interpolation / observer; }
  };

  // Run `steps` steps from the given truth and first guess; errors averaged over steps [window_start, steps).
  Result run(std::size_t steps, std::size_t window_start, const std::vector<double>& truth0, const std::vector<double>& guess0) const {
    if (window_start >= steps) throw std::invalid_argument("physical_computing::fluids::RossbyObserver::run: a window inside the run");
    const std::size_t n = p_.truth.nx;
    Model truth(p_.truth), model(model_parameters());
    truth.set_potential_vorticity(truth0);
    model.set_potential_vorticity(guess0);
    const auto stations = truth.regular_stations(p_.stride, 1);
    calx::random::Stream noise(p_.seed, 0x7055u, 0, 0);
    auto observe = [&](const std::vector<double>& q) {
      std::vector<double> y(stations.size());
      for (std::size_t i = 0; i < stations.size(); i++) y[i] = q[stations[i]] + (p_.sensor_noise > 0 ? p_.sensor_noise * noise.normal() : 0.0);
      return y;
    };
    Result r;
    std::vector<double> qt = truth.potential_vorticity(), now = observe(qt);
    double t2 = 0, eo = 0, ei = 0;
    std::size_t count = 0;
    for (std::size_t k = 0; k < steps; k++) {
      const auto qm = model.potential_vorticity(), qi = interpolate(now, p_.stride, n);
      double so = 0, si = 0, st = 0;
      for (std::size_t j = 0; j < n; j++) so += (qm[j] - qt[j]) * (qm[j] - qt[j]), si += (qi[j] - qt[j]) * (qi[j] - qt[j]), st += qt[j] * qt[j];
      r.observer_error.push_back(std::sqrt(so / static_cast<double>(n)));
      r.interpolation_error.push_back(std::sqrt(si / static_cast<double>(n)));
      if (k >= window_start) t2 += st / static_cast<double>(n), eo += r.observer_error.back(), ei += r.interpolation_error.back(), count++;
      truth.step();
      qt = truth.potential_vorticity();
      const auto next = observe(qt);
      const Model::Nudging nudge{&stations, p_.gain, &now, &next};
      model.step(&nudge);
      now = next;
    }
    r.truth_rms = std::sqrt(t2 / static_cast<double>(count));
    r.observer = eo / static_cast<double>(count) / r.truth_rms;
    r.interpolation = ei / static_cast<double>(count) / r.truth_rms;
    return r;
  }
  Result run_ec3(std::size_t steps = 300, std::size_t window_start = 150) const { return run(steps, window_start, ec3_truth(p_.truth.nx), ec3_first_guess(p_.truth.nx)); }

  // The exact slowest decay rate of the identical twin's error (the alias blocks; no model error, no noise).
  double twin_decay_rate() const { return Model(p_.truth).nudging_decay_rate(p_.stride, 1, p_.gain); }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "fluids", d.substrate = "Rossby observer";
    d.accepts = {tasks::Kind::flow, tasks::Kind::filter};
    d.inputs = {{"potential vorticity observed at the stations", "the caller's units of q"}};
    d.outputs = {{"potential vorticity on the whole line", "the caller's units of q"}};
    d.time_scale = 1 / std::max(1e-12, p_.truth.damping + p_.gain);
    d.materials.materials = {{"air", "the flow the model stands for (a model co-computer, not a laboratory device)"}};
    d.model = "the equivalent-barotropic vorticity equation (physis's BarotropicVorticity) nudged at sparse stations (Hoke and Anthes 1976), against periodic linear interpolation (the monograph's ch. 21 and EC3)";
    d.limits = {"one layer on a periodic line", "observations interpolated linearly in time across a step", "white sensor noise; model error only in β"};
    return d;
  }

 private:
  Parameters p_;
};

}  // namespace physical_computing::fluids
