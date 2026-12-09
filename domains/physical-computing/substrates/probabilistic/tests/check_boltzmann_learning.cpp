// Checks of the Boltzmann machine on p-bits (boltzmann_learning.hpp).
//
// - The exact gradient against central differences of the exact log-likelihood (step 10⁻⁵), fully visible and with
//   hidden units, to 1e-7.
// - Recovery: data drawn as the exact law of a five-unit Ising model; ascent on the exact gradient from zero reaches
//   its parameters (1e-4) and a divergence below 1e-9 (the fully visible likelihood is concave).
// - The sampled gradient (p-bit networks, persistent free chain, clamped hidden phase) against the exact gradient at
//   fixed parameters: the mean of independent estimates within four standard errors in every component.
// - Training on p-bits: the same target learned with sampled gradients ends with a divergence below 0.02 nats (from
//   its starting divergence, reported).
// - Parity of three bits: the fully visible model cannot hold it (its moments of first and second order vanish, so the
//   best pairwise law is uniform and KL = ln 2, reached to 1e-6); one hidden unit takes the divergence below 0.01 nats
//   from each of three random starts. Reported: three hidden units from one start stall on a plateau near ½ ln 2 (the
//   likelihood with hidden units is not concave).

#include <physical_computing/probabilistic/boltzmann_learning.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <vector>

using namespace physical_computing::probabilistic;

namespace {

IsingModel random_model(std::size_t n, double scale, std::uint64_t seed) {
  calx::random::Stream rng(seed, 4, 0, 0);
  IsingModel m(n);
  for (std::size_t i = 0; i < n; i++) {
    m.h[i] = scale * rng.uniform(-1, 1);
    for (std::size_t j = i + 1; j < n; j++) m.couple(i, j, scale * rng.uniform(-1, 1));
  }
  return m;
}

VisibleLaw random_law(std::size_t visible, std::uint64_t seed) {
  calx::random::Stream rng(seed, 5, 0, 0);
  VisibleLaw q(std::size_t(1) << visible);
  double z = 0;
  for (double& v : q) z += v = 0.1 + rng.uniform();
  for (double& v : q) v /= z;
  return q;
}

double fd_worst(const IsingModel& m, double beta, std::size_t visible, const VisibleLaw& q) {
  const auto g = exact_gradient(m, beta, visible, q);
  const double eps = 1e-5;
  double worst = 0;
  for (std::size_t i = 0; i < m.size(); i++) {
    IsingModel a = m, b = m;
    a.h[i] += eps, b.h[i] -= eps;
    worst = std::max(worst, std::fabs((log_likelihood(a, beta, visible, q) - log_likelihood(b, beta, visible, q)) / (2 * eps) - g.h[i]));
    for (std::size_t j = i + 1; j < m.size(); j++) {
      IsingModel c = m, d = m;
      c.J(i, j) += eps, c.J(j, i) += eps, d.J(i, j) -= eps, d.J(j, i) -= eps;
      worst = std::max(worst, std::fabs((log_likelihood(c, beta, visible, q) - log_likelihood(d, beta, visible, q)) / (2 * eps) - g.J(i, j)));
    }
  }
  return worst;
}

}  // namespace

int main() {
  calx::verification::Suite suite;

  // ---- the exact gradient ------------------------------------------------------------------------------------------
  suite.check("exact gradient, fully visible: central differences", fd_worst(random_model(5, 0.7, 1), 1.3, 5, random_law(5, 2)), 1e-7);
  suite.check("exact gradient, three visible and three hidden: central differences", fd_worst(random_model(6, 0.7, 3), 1.3, 3, random_law(3, 4)), 1e-7);

  // ---- recovery with exact gradients -------------------------------------------------------------------------------
  const double beta = 1;
  const IsingModel target = random_model(5, 0.6, 5);
  const VisibleLaw q = visible_law(target, beta, 5);
  {
    IsingModel m(5);
    for (int step = 0; step < 4000; step++) ascend(m, exact_gradient(m, beta, 5, q), 0.5);
    double worst = 0;
    for (std::size_t i = 0; i < 5; i++) {
      worst = std::max(worst, std::fabs(m.h[i] - target.h[i]));
      for (std::size_t j = 0; j < 5; j++) worst = std::max(worst, std::fabs(m.J(i, j) - target.J(i, j)));
    }
    suite.check("recovery, exact gradients: the target's parameters", worst, 1e-4);
    suite.check("recovery, exact gradients: divergence", divergence(m, beta, 5, q), 1e-9);
  }

  // ---- the sampled gradient against the exact one ------------------------------------------------------------------
  {
    const IsingModel m = random_model(5, 0.6, 6);
    const VisibleLaw qv = random_law(3, 7);
    const auto g = exact_gradient(m, beta, 3, qv);
    const int R = 120;
    std::vector<std::vector<double>> comp;
    for (int r = 0; r < R; r++) {
      SampledLearningOptions o;
      o.beta = beta, o.free_sweeps = 400, o.clamped_sweeps = 100, o.seed = 1000 + r;
      SampledGradient sg(m, 3, o);
      sg.estimate(m, qv);  // a first estimate burns the free chain in
      const auto e = sg.estimate(m, qv);
      std::vector<double> c;
      for (std::size_t i = 0; i < 5; i++) {
        c.push_back(e.h[i] - g.h[i]);
        for (std::size_t j = i + 1; j < 5; j++) c.push_back(e.J(i, j) - g.J(i, j));
      }
      comp.push_back(c);
    }
    double worst = 0;
    for (std::size_t k = 0; k < comp[0].size(); k++) {
      double mean = 0, var = 0;
      for (const auto& c : comp) mean += c[k] / R;
      for (const auto& c : comp) var += (c[k] - mean) * (c[k] - mean) / (R - 1);
      worst = std::max(worst, std::fabs(mean) / std::sqrt(var / R));
    }
    suite.check("sampled gradient (two hidden units): mean of estimates against the exact gradient (largest z)", worst, 4);
  }

  // ---- training on p-bits ------------------------------------------------------------------------------------------
  {
    IsingModel m(5);
    const double start = divergence(m, beta, 5, q);
    SampledLearningOptions o;
    o.beta = beta, o.free_sweeps = 200, o.seed = 77;
    SampledGradient sg(m, 5, o);
    for (int step = 0; step < 400; step++) ascend(m, sg.estimate(m, q), step < 200 ? 0.2 : 0.05);
    const double end = divergence(m, beta, 5, q);
    std::printf("info  training on p-bits, five units: divergence %.4f → %.5f nats over 400 steps (%llu p-bit updates)\n", start, end, static_cast<unsigned long long>(sg.updates()));
    suite.check("training on p-bits: divergence after 400 steps (nats)", end, 0.02);
  }

  // ---- parity ------------------------------------------------------------------------------------------------------
  {
    VisibleLaw parity(8, 0.0);
    for (std::uint64_t v = 0; v < 8; v++) parity[v] = (__builtin_popcountll(v) % 2 == 0) ? 0.25 : 0.0;
    IsingModel m = random_model(3, 0.3, 8);
    for (int step = 0; step < 3000; step++) ascend(m, exact_gradient(m, beta, 3, parity), 0.5);
    const double kl_visible = divergence(m, beta, 3, parity);
    suite.check("parity, fully visible: the divergence is ln 2", kl_visible - std::numbers::ln2, 1e-6);
    double worst_one = 0;
    for (std::uint64_t seed : {9, 10, 11}) {
      IsingModel mh = random_model(4, 1.0, seed);
      for (int step = 0; step < 4000; step++) ascend(mh, exact_gradient(mh, beta, 3, parity), 0.5);
      worst_one = std::max(worst_one, divergence(mh, beta, 3, parity));
    }
    IsingModel m3 = random_model(6, 1.0, 10);
    for (int step = 0; step < 4000; step++) ascend(m3, exact_gradient(m3, beta, 3, parity), 0.5);
    const double kl3 = divergence(m3, beta, 3, parity);
    std::printf("info  parity of three bits: fully visible KL = %.6f nats (ln 2); one hidden unit, worst of three starts, KL = %.4f; three hidden units from one start KL = %.4f (½ ln 2 = %.4f)\n",
                kl_visible, worst_one, kl3, 0.5 * std::numbers::ln2);
    suite.check("parity, one hidden unit: divergence after 4000 exact steps, worst of three starts (nats)", worst_one, 0.01);
  }

  return suite.done();
}
