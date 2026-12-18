// Multi-sector Armington economy with Cobb-Douglas production. Calibrate
// the expenditure, production, income and cross-border transfer accounts.
// The guide in equilibrium/README.md states assumptions and references.
#pragma once

#include <calx/linalg/rectangular.hpp>
#include <economics/production/input_output.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace economics::equilibrium {
using calx::linalg::Matrix;
using calx::linalg::Rectangular;
using Vector = std::vector<double>;
using Routes = std::vector<Matrix>; // [sector](origin,destination)

struct Benchmark {
  Routes purchases;           // purchaser values, including tariffs and domestic sales
  Routes tariff;              // ad valorem rates, domestic diagonal zero
  std::vector<Matrix> inputs; // [region](input sector, output sector) cost shares
  Vector elasticity;          // positive trade elasticities sigma-1
  std::size_t regions() const { return inputs.size(); }
  std::size_t sectors() const { return elasticity.size(); }
};

struct Accounts {
  Rectangular spending, sales; // sector purchases incl. tariff, producer revenue net of tariff
  Rectangular labour_share, final_share;
  Vector value_added, duty, budget, transfer; // net transfer positive for a deficit
};

struct Scenario {
  Routes transport_hat;         // iceberg factor relative to baseline
  Routes tariff;                // new levels
  Rectangular productivity_hat; // Hicks-neutral ratios
  Vector labour_hat;            // relative workforce, also scales number of consumers
  double transfer_scale = 1;    // 0 removes all baseline imbalances
};

namespace detail {
inline void require(bool condition, const char* reason) {
  if (!condition) throw std::invalid_argument(reason);
}
inline bool positive(double x) { return x > 0 && std::isfinite(x); }
inline bool nonnegative(double x) { return x >= 0 && std::isfinite(x); }

inline bool fits(std::size_t r, std::size_t c) { return r && c && c <= Vector{}.max_size() / r; }
inline bool shape(const Matrix& x, std::size_t n) { return x.n == n && fits(n, n) && x.a.size() == n * n; }
inline bool shape(const Rectangular& x, std::size_t n, std::size_t s) {
  return x.rows == n && x.cols == s && fits(n, s) && x.a.size() == n * s;
}
inline void check_routes(const Routes& routes, std::size_t n, std::size_t s, bool tariffs = false) {
  require(routes.size() == s, "equilibrium: one route table per sector");
  for (const auto& m : routes) {
    require(shape(m, n), "equilibrium: route dimensions");
    for (double x : m.a)
      require(nonnegative(x), "equilibrium: negative or nonfinite route entry");
    if (tariffs)
      for (std::size_t i = 0; i < n; ++i)
        require(m(i, i) == 0, "equilibrium: no tariff on domestic sales");
  }
}
inline void check_scenario(const Benchmark& b, const Scenario& s) {
  const auto n = b.regions(), k = b.sectors();
  check_routes(s.tariff, n, k, true);
  check_routes(s.transport_hat, n, k);
  for (const auto& m : s.transport_hat)
    for (double v : m.a)
      require(positive(v), "equilibrium: transport ratios must be positive");
  require(shape(s.productivity_hat, n, k) && s.labour_hat.size() == n, "equilibrium: scenario dimensions");
  for (double v : s.productivity_hat.a)
    require(positive(v), "equilibrium: productivity must be positive");
  for (double v : s.labour_hat)
    require(positive(v), "equilibrium: workforce must be positive");
  require(nonnegative(s.transfer_scale), "equilibrium: invalid transfer multiplier");
}
} // namespace detail

// Recover final consumption by subtracting all intermediate purchases.
// The residual budget after labour income and local duties is a transfer.
// There is no external rest of world to absorb a balancing discrepancy.
inline Accounts calibrate(const Benchmark& b) {
  using namespace detail;
  const auto n = b.regions(), k = b.sectors();
  require(fits(n, k), "equilibrium: nonempty regions and sectors");
  check_routes(b.purchases, n, k);
  check_routes(b.tariff, n, k, true);
  for (double v : b.elasticity)
    require(positive(v), "equilibrium: invalid trade elasticity");
  Accounts q{Rectangular(n, k), Rectangular(n, k), Rectangular(n, k), Rectangular(n, k),
             Vector(n),         Vector(n),         Vector(n),         Vector(n)};
  for (std::size_t i = 0; i < n; ++i) {
    require(shape(b.inputs[i], k), "equilibrium: one square cost matrix per region");
    for (std::size_t s = 0; s < k; ++s) {
      double intermediate = 0;
      for (std::size_t h = 0; h < k; ++h) {
        const auto share = b.inputs[i](h, s);
        require(nonnegative(share), "equilibrium: invalid input cost share");
        intermediate += share;
      }
      require(intermediate < 1, "equilibrium: positive labour cost share required");
      q.labour_share(i, s) = 1 - intermediate;
      for (std::size_t j = 0; j < n; ++j) {
        const auto flow = b.purchases[s](i, j), t = b.tariff[s](i, j);
        const auto net = flow / (1 + t);
        q.spending(j, s) += flow;
        q.sales(i, s) += net;
        q.duty[j] += t * net;
      }
      require(positive(q.sales(i, s)), "equilibrium: zero or nonfinite sector sales");
      q.value_added[i] += q.labour_share(i, s) * q.sales(i, s);
    }
  }
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t h = 0; h < k; ++h) {
      const auto x = q.spending(i, h);
      require(positive(x), "equilibrium: positive sector spending required");
      double cost = 0;
      for (std::size_t s = 0; s < k; ++s)
        cost += b.inputs[i](h, s) * q.sales(i, s);
      require(cost <= x * (1 + 1e-13), "equilibrium: intermediate use exceeds purchases");
      q.final_share(i, h) = std::max(0., x - cost);
      q.budget[i] += q.final_share(i, h);
    }
    require(positive(q.budget[i]) && positive(q.value_added[i]) && nonnegative(q.duty[i]),
            "equilibrium: invalid household accounts");
    for (std::size_t h = 0; h < k; ++h)
      q.final_share(i, h) /= q.budget[i];
    q.transfer[i] = q.budget[i] - q.value_added[i] - q.duty[i];
    require(std::isfinite(q.transfer[i]), "equilibrium: transfer overflow");
  }
  require(positive(std::accumulate(q.value_added.begin(), q.value_added.end(), 0.)),
          "equilibrium: global value added overflow");
  return q;
}

inline Scenario unchanged(const Benchmark& b) {
  calibrate(b);
  const auto n = b.regions(), k = b.sectors();
  Scenario s{Routes(k, Matrix(n)), b.tariff, Rectangular(n, k), Vector(n, 1)};
  for (auto& a : s.transport_hat)
    std::fill(a.a.begin(), a.a.end(), 1.);
  std::fill(s.productivity_hat.a.begin(), s.productivity_hat.a.end(), 1.);
  return s;
}

struct Aggregation {
  Benchmark benchmark;
  // Total variation between a buyer's observed sourcing shares and the
  // common shares used for its region and input sector. Zero for no use.
  std::vector<Matrix> intermediate_distance; // [destination](input sector, buying sector)
  Rectangular final_distance;                // destination by input sector
};

// From a zero-duty table, product order region*sectors+sector. Retain
// source-destination totals. The model pools origin shares across buyers.
inline Aggregation from_input_output(const InputOutputTable& table, const Rectangular& final_by_region,
                                     const Vector& elasticity, double tolerance = 1e-9) {
  using namespace detail;
  const auto m = table.n(), n = final_by_region.cols, k = elasticity.size();
  require(fits(n, k) && m == n * k && shape(table.z, m) && shape(final_by_region, m, n) &&
              table.final_demand.size() == m && table.value_added.size() == m,
          "equilibrium: incompatible input-output dimensions");
  require(nonnegative(tolerance) && tolerance < 1, "equilibrium: invalid balance tolerance");
  for (double v : table.z.a)
    require(nonnegative(v), "equilibrium: invalid intermediate flow");
  for (double v : final_by_region.a)
    require(nonnegative(v), "equilibrium: invalid final demand");
  Aggregation out{{Routes(k, Matrix(n)), Routes(k, Matrix(n)), std::vector<Matrix>(n, Matrix(k)), elasticity},
                  std::vector<Matrix>(n, Matrix(k)),
                  Rectangular(n, k)};
  auto& b = out.benchmark;
  const auto x = table.output();
  for (std::size_t a = 0; a < m; ++a) {
    require(positive(x[a]) && positive(table.value_added[a]) && nonnegative(table.final_demand[a]),
            "equilibrium: invalid input-output totals");
    double row = 0, col = table.value_added[a];
    for (std::size_t j = 0; j < n; ++j) {
      const auto f = final_by_region(a, j);
      row += f;
      b.purchases[a % k](a / k, j) += f;
    }
    for (std::size_t c = 0; c < m; ++c) {
      col += table.z(c, a);
      b.inputs[a / k](c % k, a % k) += table.z(c, a) / x[a];
      b.purchases[a % k](a / k, c / k) += table.z(a, c);
    }
    require(std::abs(row - table.final_demand[a]) <= tolerance * x[a] && std::abs(col - x[a]) <= tolerance * x[a],
            "equilibrium: unbalanced input-output table");
  }
  const auto q = calibrate(b);
  for (std::size_t j = 0; j < n; ++j)
    for (std::size_t s = 0; s < k; ++s) {
      const auto distance = [&](const auto& buyer) {
        double use = 0, d = 0;
        for (std::size_t i = 0; i < n; ++i)
          use += buyer(i * k + s);
        if (use == 0) return 0.;
        for (std::size_t i = 0; i < n; ++i)
          d += std::abs(buyer(i * k + s) / use - b.purchases[s](i, j) / q.spending(j, s));
        return d / 2;
      };
      out.final_distance(j, s) = distance([&](auto a) { return final_by_region(a, j); });
      for (std::size_t h = 0; h < k; ++h)
        out.intermediate_distance[j](s, h) = distance([&](auto a) { return table.z(a, j * k + h); });
    }
  return out;
}
} // namespace economics::equilibrium
