// Conditional Gaussian likelihood, profiled over an explicit K600 grid.
// Inputs are independent windows conditional on their opening distributions.
#pragma once
#include "stream_metabolism.hpp"
#include <array>
#include <span>
#include <utility>

namespace hydrology::metabolism {
struct Covariance {
  double production_variance, respiration_variance, covariance;
};
struct Fit {
  Metabolism rates;
  double negative_log_likelihood;
  std::size_t observations;
  double separation;                     // sine of the angle between whitened regressor columns
  std::optional<Covariance> conditional; // fixed k600 and noise, interior only
};
enum class Pooling { shared, per_window };
struct Trial {
  double k600, negative_log_likelihood;
  std::vector<Fit> fits; // one common fit or one per window
};
struct Profile {
  std::vector<Trial> trials;
  std::size_t minimum = 0;
  const Trial& best() const { return trials.at(minimum); }
  std::vector<std::size_t> support(double max_delta_nll) const {
    detail::nonnegative(max_delta_nll);
    const auto optimum = best().negative_log_likelihood;
    std::vector<std::size_t> indices;
    for (std::size_t j = 0; j < trials.size(); ++j)
      if (trials[j].negative_log_likelihood - optimum <= max_delta_nll) indices.push_back(j);
    return indices;
  }
};

namespace detail {
// Streaming QR for two columns and the right-hand side. The unrepresented
// rows contribute only a constant to every residual sum of squares.
class Regression {
  using Row = std::array<long double, 3>;
  Row first{}, second{};
  long double residual = 0, normalizer = 0;
  std::size_t count = 0;

  static void rotate(Row& row, Row& incoming, std::size_t j) {
    if (incoming[j] == 0) return;
    const auto h = std::hypot(row[j], incoming[j]);
    const auto c = row[j] / h, s = incoming[j] / h;
    row[j] = h;
    for (std::size_t k = j + 1; k < 3; ++k) {
      const auto x = row[k], y = incoming[k];
      row[k] = c * x + s * y;
      incoming[k] = c * y - s * x;
    }
  }

public:
  void add(const Record& r, double k600, Noise n) {
    // Conditional mean = base + u * production + v * respiration.
    long double base = r.start, u = 0, v = 0, variance = square(n.initial_sd);
    for (const auto& d : r.data) {
      const Step s(d, k600, n, variance);
      base = s.a * base + s.equilibration;
      u = s.a * u + s.production;
      v = s.a * v + s.respiration;
      variance = s.filtered_variance;
      if (!d.observation) continue;
      const auto sigma = std::sqrt(s.measurement_variance);
      Row row{u / sigma, v / sigma, (*d.observation - base) / sigma};
      rotate(first, row, 0);
      rotate(second, row, 1);
      residual += square(row[2]);
      normalizer += normalization(s.measurement_variance);
      ++count;
      base = s.retained * base + s.gain * (*d.observation);
      u *= s.retained;
      v *= s.retained;
    }
  }

  Fit solve(double k600) const {
    const auto [a, b, y] = first;
    const auto d = second[1], z = second[2];
    const auto norm = std::hypot(b, d);
    if (count < 2 || a <= 0 || norm <= 0 || d <= 1e-12L * norm)
      throw std::domain_error("metabolism: unidentifiable production and respiration");
    // The constrained minimum lies either in the interior or on a
    // nonnegative coordinate ray. Include the origin for both rays.
    long double p = 0, r = 0, best = square(y) + square(z);
    auto candidate = [&](long double x, long double w) {
      if (x < 0 || w < 0) return;
      const auto value = square(y - a * x - b * w) + square(z - d * w);
      if (value < best) {
        p = x;
        r = w;
        best = value;
      }
    };
    candidate(y / a, 0);
    candidate(0, (b * y + d * z) / square(norm));
    candidate((y - b * (z / d)) / a, z / d);
    Fit out{{checked(p), checked(r), k600}, checked((best + residual + normalizer) / 2), count, checked(d / norm), {}};
    if (p > 0 && r > 0)
      out.conditional =
          Covariance{checked((1 + square(b / d)) / square(a)), checked(1 / square(d)), checked(-b / (a * square(d)))};
    return out;
  }
};
} // namespace detail

// A supplied grid makes the search range, resolution and alternative
// near-optima visible. A singleton grid fixes the exchange coefficient.
inline Profile profile(std::span<const Window> windows, std::span<const double> grid, Noise noise,
                       Pooling pooling = Pooling::shared) {
  detail::validate(noise);
  detail::require(!windows.empty() && !grid.empty(), "metabolism: missing windows or exchange grid");
  detail::require(pooling == Pooling::shared || pooling == Pooling::per_window, "metabolism: invalid pooling");
  std::vector<detail::Record> records;
  for (const auto& w : windows)
    records.push_back(detail::prepare(w));
  Profile out;
  for (auto k : grid) {
    detail::nonnegative(k);
    detail::require(out.trials.empty() || k > out.trials.back().k600, "metabolism: exchange grid must strictly increase");
    Trial t{k, 0, {}};
    detail::Regression group;
    long double total = 0;
    for (const auto& data : records) {
      group.add(data, k, noise);
      if (pooling == Pooling::per_window) {
        t.fits.push_back(group.solve(k));
        total += t.fits.back().negative_log_likelihood;
        group = {};
      }
    }
    if (pooling == Pooling::shared) {
      t.fits.push_back(group.solve(k));
      total = t.fits.front().negative_log_likelihood;
    }
    t.negative_log_likelihood = detail::checked(total);
    if (out.trials.empty() || t.negative_log_likelihood < out.best().negative_log_likelihood)
      out.minimum = out.trials.size();
    out.trials.push_back(std::move(t));
  }
  return out;
}
} // namespace hydrology::metabolism
