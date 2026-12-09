// Checks of learning in an elastic network of springs (spring_learning.hpp).
//
// - Two springs in series, stretched along their line: the middle node moves δ k₂/(k₁ + k₂) and the stored energy is
//   ½ k₁k₂/(k₁ + k₂) δ² (closed forms, 1e−12).
// - Small displacements: on a 6 × 6 triangular lattice held along its bottom row, the outputs' displacements agree with
//   the linear-elastic solve on the rest stiffness matrix (assembled here, apart from the header) to a relative O(δ):
//   below 1e−2 at δ = 1e−3, the difference halving with δ (ratio within 5% of 2).
// - The adjoint gradient equals central differences of the cost through the equilibrium (relative 1e−6).
// - Equilibrium propagation: the one-sided estimate's error halves with β (within 5% of 2), the symmetric one's
//   quarters (within 5% of 4).
// - Learning the allosteric task: the top source pulled up by 0.05 spacings draws two side nodes in by about 0.006
//   spacings; they are asked to move out by 0.015 each, an inversion of the network's response. Equilibrium propagation
//   learns it to below 1e−12 of the starting cost, coupled learning to below 1e−8, with stiffnesses inside their bounds;
//   the number of springs driven to the lower bound (pruned in effect) is reported.
// - The learnt response in the linear limit (the linear solve on the learnt stiffnesses) is reported against the target:
//   the task was learnt at a finite strain, so the two differ at O(δ); held below 25%.
// - Materials: a silicone elastomer, no critical raw material.

#include <physical_computing/learning/spring_learning.hpp>

#include <calx/linalg/cholesky.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

using namespace physical_computing;
using namespace physical_computing::learning;
using SN = SpringLearningNetwork;

namespace {

// The linear-elastic response of the outputs to source displacements, from the stiffness matrix at rest
// K = Σ_e k_e u_e u_eᵀ (blocks ±), solved on the free nodes.
std::vector<double> linear_response(const ElasticLattice& L, const std::vector<double>& k, const std::set<std::size_t>& held, const std::vector<std::size_t>& sources,
                                    const std::vector<double>& input, const std::vector<SN::Output>& outputs) {
  const std::size_t n = L.positions.size();
  std::vector<long> index(n, -1);
  std::size_t free = 0;
  for (std::size_t i = 0; i < n; i++)
    if (!held.count(i) && std::find(sources.begin(), sources.end(), i) == sources.end()) index[i] = static_cast<long>(free++);
  std::vector<double> u_fixed(2 * n, 0.0);
  for (std::size_t s = 0; s < sources.size(); s++) u_fixed[2 * sources[s]] = input[2 * s], u_fixed[2 * sources[s] + 1] = input[2 * s + 1];
  calx::linalg::Matrix K(2 * free);
  std::vector<double> rhs(2 * free, 0.0);
  for (std::size_t e = 0; e < L.springs.size(); e++) {
    const auto [a, b] = L.springs[e];
    const double dx = L.positions[b][0] - L.positions[a][0], dy = L.positions[b][1] - L.positions[a][1], d = std::hypot(dx, dy);
    const double u[2] = {dx / d, dy / d};
    const std::size_t ends[2] = {a, b};
    for (int p = 0; p < 2; p++)
      for (int q = 0; q < 2; q++) {
        if (index[ends[p]] < 0) continue;
        const double sign = p == q ? 1.0 : -1.0;
        for (int i = 0; i < 2; i++)
          for (int j = 0; j < 2; j++) {
            const double kij = sign * k[e] * u[i] * u[j];
            const std::size_t row = 2 * static_cast<std::size_t>(index[ends[p]]) + static_cast<std::size_t>(i);
            if (index[ends[q]] >= 0)
              K(row, 2 * static_cast<std::size_t>(index[ends[q]]) + static_cast<std::size_t>(j)) += kij;
            else
              rhs[row] -= kij * u_fixed[2 * ends[q] + static_cast<std::size_t>(j)];
          }
      }
  }
  const auto disp = calx::linalg::cholesky_solve(calx::linalg::cholesky(K), rhs);
  std::vector<double> out;
  for (const auto& o : outputs) out.push_back(disp[2 * static_cast<std::size_t>(index[o.node]) + static_cast<std::size_t>(o.axis)]);
  return out;
}

std::string sci(double x) {
  char b[32];
  std::snprintf(b, sizeof b, "%.3g", x);
  return b;
}

double max_relative(const std::vector<double>& a, const std::vector<double>& b) {
  double w = 0, n = 0;
  for (std::size_t i = 0; i < a.size(); i++) w = std::max(w, std::fabs(a[i] - b[i])), n = std::max(n, std::fabs(b[i]));
  return w / n;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // Two springs in series.
  {
    ElasticLattice chain{{{0, 0}, {1, 0}, {2, 0}}, {{0, 1}, {1, 2}}};
    SN net(chain, {0}, {2}, {{1, 0}});
    const double k1 = 1, k2 = 3, delta = 0.1;
    net.set_stiffnesses({k1, k2});
    const double u = net.response({delta, 0})[0];
    const double energy = net.stored_energy({delta, 0});
    s.check("series: displacement δ k₂/(k₁+k₂) and energy ½ k₁k₂/(k₁+k₂) δ²",
            std::max(std::fabs(u - delta * k2 / (k1 + k2)), std::fabs(energy - 0.5 * k1 * k2 / (k1 + k2) * delta * delta)), 1e-12);
  }

  const auto L = triangular_lattice(6, 6);
  const std::vector<std::size_t> held{0, 1, 2, 3, 4, 5}, sources{32};
  const std::vector<SN::Output> outputs{{12, 0}, {17, 0}};
  const std::set<std::size_t> held_set(held.begin(), held.end());
  const SN net(L, held, sources, outputs);

  // Small displacements against the linear solve.
  {
    const auto diff = [&](double delta) {
      const std::vector<double> in{0.0, delta};
      return max_relative(net.response(in), linear_response(L, net.stiffnesses(), held_set, sources, in, outputs));
    };
    const double d1 = diff(1e-3), d2 = diff(5e-4);
    s.require("small displacements: the linear-elastic solve, to a relative O(δ)", d1 < 1e-2 && std::fabs(d1 / d2 - 2) < 0.1,
              "relative difference " + std::to_string(d1) + " at δ = 1e-3, ratio " + std::to_string(d1 / d2) + " on halving");
  }

  const double delta = 0.05;
  const std::vector<Example> task{{{0.0, delta}, {-0.3 * delta, 0.3 * delta}}};
  const auto exact = net.exact_gradient(task[0]);

  // The adjoint against central differences.
  {
    const double h = 1e-5;
    std::vector<double> fd(exact.size());
    for (std::size_t e = 0; e < exact.size(); e++) {
      auto kp = net.stiffnesses(), km = kp;
      kp[e] += h, km[e] -= h;
      SN a = net, b = net;
      a.set_stiffnesses(kp), b.set_stiffnesses(km);
      fd[e] = (a.cost(task[0]) - b.cost(task[0])) / (2 * h);
    }
    s.check("adjoint gradient: central differences through the equilibrium", max_relative(fd, exact), 1e-6);
  }

  // Equilibrium propagation's orders.
  {
    const auto err = [&](double beta, bool symmetric) { return max_relative(net.propagation_gradient(task[0], beta, symmetric), exact); };
    const double o1 = err(1e-2, false), o2 = err(5e-3, false), s1 = err(1e-2, true), s2 = err(5e-3, true);
    s.require("equilibrium propagation: one-sided error O(β)", std::fabs(o1 / o2 - 2) < 0.1, std::to_string(o1) + " at β = 0.01, ratio " + std::to_string(o1 / o2));
    s.require("equilibrium propagation: symmetric error O(β²)", std::fabs(s1 / s2 - 4) < 0.2, std::to_string(s1) + " at β = 0.01, ratio " + std::to_string(s1 / s2));
  }

  // Learning the inversion.
  {
    const auto before = net.response(task[0].input);
    const double c0 = net.mean_cost(task);
    const auto learn = [&](SN::Rule rule, double rate, double nudge) {
      SN m = net;
      m.train(task, 1000, rate, nudge, rule);
      const auto& k = m.stiffnesses();
      int pruned = 0;
      bool inside = true;
      for (double x : k) pruned += x <= 0.05 * (1 + 1e-12), inside = inside && x >= 0.05 && x <= 20;
      return std::tuple{m, m.mean_cost(task) / c0, pruned, inside};
    };
    const auto [ep, ep_ratio, ep_pruned, ep_inside] = learn(SN::Rule::equilibrium_propagation, 1000, 1e-2);
    s.require("equilibrium propagation learns the inversion", ep_ratio < 1e-12 && ep_inside,
              "outputs " + std::to_string(before[0]) + ", " + std::to_string(before[1]) + " at the start; cost ratio " + sci(ep_ratio) + ", " +
                  std::to_string(ep_pruned) + " of " + std::to_string(L.springs.size()) + " springs at the lower bound");
    const auto [cl, cl_ratio, cl_pruned, cl_inside] = learn(SN::Rule::coupled_learning, 1e4, 0.1);
    s.require("coupled learning learns the inversion", cl_ratio < 1e-8 && cl_inside,
              "cost ratio " + sci(cl_ratio) + ", " + std::to_string(cl_pruned) + " springs at the lower bound");
    const auto lin = linear_response(L, ep.stiffnesses(), held_set, sources, task[0].input, outputs);
    const double dev = max_relative(lin, task[0].target);
    s.require("the learnt response in the linear limit, against the target", dev < 0.25,
              "relative deviation " + std::to_string(dev) + " (linear outputs " + std::to_string(lin[0]) + ", " + std::to_string(lin[1]) + ")");
  }

  s.require("materials: no critical raw material", net.describe().materials.critical().empty());
  return s.done();
}
