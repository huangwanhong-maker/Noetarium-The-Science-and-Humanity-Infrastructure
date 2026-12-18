// Feeding links only. Rows are prey, columns are consumers. An unconsumed
// producer and a consumer with an unknown diet cannot be distinguished
// from network structure alone. Resolve missing diets before calling.
#pragma once

#include <ecology/foodweb/network.hpp>
#include <morphe/combinatorics/graph.hpp>

#include <optional>
#include <utility>

namespace ecology::foodweb {

struct Trophic {
  std::vector<std::size_t> basal;
  Matrix diet;   // (consumer,prey), row sums 1 except zero basal rows
  Matrix visits; // expected visits (start,node), including the starting node
  Matrix source; // absorption probabilities (consumer,basal), all other columns zero
  Vector level, omnivory, path_variance, effective_prey;
  std::optional<double> incoherence; // weighted RMS deviation from a unit trophic step
};

inline Trophic trophic(const Matrix& feeding) {
  using namespace detail;
  validate(feeding);
  const auto n = feeding.n;
  Trophic t;
  t.diet = Matrix(n);
  t.effective_prey.resize(n);
  Vector end(n), amount(n);
  for (std::size_t j = 0; j < n; ++j) {
    for (std::size_t i = 0; i < n; ++i)
      amount[j] += feeding(i, j);
    if (checked(amount[j]) == 0) {
      end[j] = 1;
      t.basal.push_back(j);
      continue;
    }
    double entropy = 0;
    for (std::size_t i = 0; i < n; ++i) {
      const auto p = feeding(i, j) / amount[j];
      t.diet(j, i) = p;
      if (p > 0) entropy -= p * std::log(p);
    }
    t.effective_prey[j] = std::exp(entropy);
  }
  t.visits = visits(t.diet, end);
  t.source = Matrix(n);
  t.level = calx::linalg::multiply(t.visits, Vector(n, 1));
  t.omnivory.resize(n);
  const auto weight = total(amount);
  double variance = 0;
  for (std::size_t j = 0; j < n; ++j) {
    for (auto b : t.basal)
      t.source(j, b) = t.visits(j, b);
    for (std::size_t i = 0; i < n; ++i) {
      const auto d = t.level[j] - t.level[i] - 1;
      t.omnivory[j] += t.diet(j, i) * d * d;
    }
    if (weight > 0) variance += amount[j] / weight * t.omnivory[j];
  }
  if (weight > 0) t.incoherence = std::sqrt(checked(variance));
  // Total variance equals expected accumulated one-step conditional
  // variance. This avoids subtracting squared large raw moments.
  t.path_variance = calx::linalg::multiply(t.visits, t.omnivory);
  for (double& v : t.path_variance)
    v = std::max(0., checked(v));
  return t;
}

// Derivative of the target level with respect to each log feeding weight,
// holding all other raw weights fixed. Missing links stay absent.
inline Matrix level_sensitivity(const Trophic& t, std::size_t target) {
  using namespace detail;
  validate(t.visits, true);
  validate(t.diet);
  const auto n = t.diet.n;
  require(t.visits.n == n && target < n, "foodweb: incompatible trophic result or target");
  validate(t.level, n);
  Matrix derivative(n);
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j)
      derivative(i, j) = checked(t.visits(target, j) * t.diet(j, i) * (t.level[i] + 1 - t.level[j]));
  return derivative;
}

struct Directionality {
  std::vector<std::size_t> component;
  Vector height;                     // centered separately in each weak component
  std::optional<double> incoherence; // minimized weighted mean squared distance from unit step
  std::optional<double> mean_step;
};

// MacKay, Johnson and Sansom (2020). Solve the normal equations on
// each weak component. Loops add residual weight but no height gradient.
inline Directionality directionality(const Matrix& edges) {
  using namespace detail;
  validate(edges);
  const auto n = edges.n;
  const auto weight = total(edges.a);
  morphe::combinatorics::Multigraph graph{n, {}};
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j)
      if (edges(i, j) > 0 && i != j) graph.edges.push_back({i, j});
  const auto forest = morphe::combinatorics::spanning_forest(graph);
  Directionality d{forest.component, Vector(n), {}, {}};
  std::vector<std::vector<std::size_t>> groups(forest.components());
  for (std::size_t i = 0; i < n; ++i)
    groups[d.component[i]].push_back(i);
  for (const auto& ids : groups) {
    if (ids.size() == 1) continue;
    // Pin one height and solve the reduced weighted Laplacian.
    const auto m = ids.size() - 1;
    Matrix laplace(m);
    Vector rhs(m);
    for (std::size_t i = 0; i < m; ++i)
      for (std::size_t j = 0; j <= m; ++j)
        if (i != j) {
          const double out = edges(ids[i], ids[j]), in = edges(ids[j], ids[i]);
          laplace(i, i) += in + out;
          if (j < m) laplace(i, j) = -in - out;
          rhs[i] += in - out;
        }
    const auto qr = calx::linalg::qr(calx::linalg::Rectangular::from_square(laplace));
    if (qr.rank != m) throw std::runtime_error("foodweb: poorly resolved feeding component");
    auto h = calx::linalg::least_squares(qr, rhs);
    h.push_back(0);
    const auto mu = total(h) / static_cast<double>(ids.size());
    for (std::size_t i = 0; i <= m; ++i)
      d.height[ids[i]] = h[i] - mu;
  }
  if (weight > 0) {
    double f = 0, mean = 0;
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t j = 0; j < n; ++j) {
        const double step = d.height[j] - d.height[i], p = edges(i, j) / weight;
        mean += p * step;
        f += p * (step - 1) * (step - 1);
      }
    d.incoherence = checked(f);
    d.mean_step = checked(mean);
  }
  return d;
}

struct Cascade {
  std::vector<std::vector<std::size_t>> waves; // first entry is the set of primary losses
  std::vector<std::size_t> survivors;
  Vector retained; // fraction of original diet still available at the end
};

// Irreversible bottom-up loss. Require a positive directed path from a
// surviving *original* basal compartment in addition to the diet threshold.
// No prey switching, energetic substitution or top-down feedback.
inline Cascade cascade(const Matrix& feeding, const std::vector<std::size_t>& removed, const Vector& minimum) {
  using namespace detail;
  const auto t = trophic(feeding);
  const auto n = feeding.n;
  validate(minimum, n);
  for (double v : minimum)
    require(v <= 1, "foodweb: required diet fraction exceeds one");
  Cascade result{{removed}, {}, Vector(n)};
  std::vector<char> active(n, 1), basal(n);
  for (auto b : t.basal)
    basal[b] = 1;
  for (auto i : removed) {
    require(i < n && active[i], "foodweb: duplicate or invalid removal");
    active[i] = 0;
  }
  for (;;) {
    std::vector<char> supported(n);
    std::vector<std::size_t> queue, lost;
    for (auto b : t.basal)
      if (active[b]) {
        queue.push_back(b);
        supported[b] = 1;
      }
    for (std::size_t h = 0; h < queue.size(); ++h)
      for (std::size_t i = 0; i < n; ++i)
        if (active[i] && !supported[i] && feeding(queue[h], i) > 0) {
          supported[i] = 1;
          queue.push_back(i);
        }
    for (std::size_t j = 0; j < n; ++j) {
      double total_weight = 0, remaining = 0;
      for (std::size_t i = 0; i < n; ++i) {
        total_weight += feeding(i, j);
        if (active[i]) remaining += feeding(i, j);
      }
      result.retained[j] = basal[j] ? double(active[j]) : remaining / total_weight;
      if (active[j] && (!supported[j] || result.retained[j] < minimum[j])) lost.push_back(j);
    }
    if (lost.empty()) break;
    for (auto i : lost)
      active[i] = 0;
    result.waves.push_back(std::move(lost));
  }
  for (std::size_t i = 0; i < n; ++i)
    if (active[i]) result.survivors.push_back(i);
  return result;
}

} // namespace ecology::foodweb
