// Error-weighted positive matrix factorization with explicit missing
// cells and optional Huber loss. Each half-step solves scaled NNLS
// subproblems using a touching quadratic majorant.
#pragma once

#include "observations.hpp"
#include <calx/random/stream.hpp>
#include <cstdint>

namespace air_quality::receptor {

struct Factors {
  Rectangular contributions; // G, sample x source
  Rectangular profiles;      // F, source x species
};

struct Options {
  std::size_t sweeps = 500;
  double tolerance = 1e-4; // normalized projected gradient
  bool accelerate = true;
  double huber = std::numeric_limits<double>::infinity(); // in uncertainty units
};
struct Diagnostics {
  double q = 0; // ordinary weighted sum of squares, including outliers
  double objective = 0;
  double stationarity = 0;
  std::size_t count = 0, downweighted = 0, inactive = 0;
  Values by_species;
};

namespace detail {
inline void check(const Factors& model) {
  profiles(model.profiles);
  profiles(model.contributions);
  if (model.contributions.cols != model.profiles.rows) throw std::invalid_argument("receptor: unaligned factors");
}

inline void normalize(Factors& m) {
  auto& f = m.profiles;
  auto& g = m.contributions;
  for (std::size_t k = 0; k < f.rows; ++k) {
    long double s = 0;
    for (std::size_t j = 0; j < f.cols; ++j)
      s += f(k, j);
    for (std::size_t i = 0; i < g.rows; ++i)
      g(i, k) = finite(g(i, k) * s);
    if (s)
      for (std::size_t j = 0; j < f.cols; ++j)
        f(k, j) = finite(f(k, j) / s);
  }
}
inline long double prediction(const Factors& m, std::size_t i, std::size_t j) {
  long double total = 0;
  for (std::size_t k = 0; k < m.profiles.rows; ++k)
    total += static_cast<long double>(m.contributions(i, k)) * m.profiles(k, j);
  return total;
}

inline void update(const Panel& p, Factors& m, bool contributions, double huber) {
  const auto blocks = contributions ? p.samples() : p.species();
  const auto span = contributions ? p.species() : p.samples();
  const auto rank = m.profiles.rows;
  for (std::size_t b = 0; b < blocks; ++b) {
    Rectangular a(span, rank);
    Values y(span);
    for (std::size_t h = 0; h < span; ++h) {
      const auto i = contributions ? b : h, j = contributions ? h : b;
      if (!p.has(i, j)) continue;
      const auto x = p.concentration()(i, j), u = p.uncertainty()(i, j);
      long double w = 1.L / u;
      if (std::isfinite(huber)) {
        const auto r = std::abs((x - prediction(m, i, j)) / u);
        if (r > huber) w *= std::sqrt(huber / r);
      }
      for (std::size_t k = 0; k < rank; ++k)
        a(h, k) = finite(w * (contributions ? m.profiles(k, j) : m.contributions(i, k)));
      y[h] = finite(w * x);
    }
    const Design design(std::move(a), std::move(y));
    const auto z = design.physical(design.solve());
    for (std::size_t k = 0; k < rank; ++k) {
      if (contributions)
        m.contributions(b, k) = z[k];
      else
        m.profiles(k, b) = z[k];
    }
  }
}
} // namespace detail

// A normalized KKT residual. For each coordinate, divide its score by
// the norm of the corresponding uncertainty-scaled design column.
inline Diagnostics assess(const Panel& p, const Factors& m, double huber = std::numeric_limits<double>::infinity()) {
  detail::check(m);
  const auto& g = m.contributions;
  const auto& f = m.profiles;
  if (!(huber > 0) || g.rows != p.samples() || f.cols != p.species())
    throw std::invalid_argument("receptor: invalid loss or factor dimensions");
  Diagnostics out;
  out.by_species.assign(f.cols, 0);
  const auto n = g.a.size() + f.a.size();
  std::vector<long double> score(n), norm2(n);
  const auto add = [&](std::size_t id, long double a, long double psi) {
    score[id] += a * psi;
    norm2[id] += a * a;
  };
  long double loss = 0, q = 0;
  for (std::size_t i = 0; i < g.rows; ++i)
    for (std::size_t j = 0; j < f.cols; ++j)
      if (p.has(i, j)) {
        ++out.count;
        const auto u = p.uncertainty()(i, j);
        const long double r = (p.concentration()(i, j) - detail::prediction(m, i, j)) / u;
        const auto abs = std::abs(r);
        const long double psi = abs > huber ? std::copysign(huber, r) : r;
        out.downweighted += abs > huber;
        loss += abs > huber ? huber * (2 * abs - huber) : r * r;
        q += r * r;
        out.by_species[j] = detail::finite(out.by_species[j] + r * r);
        for (std::size_t k = 0; k < f.rows; ++k) {
          add(i * g.cols + k, static_cast<long double>(f(k, j)) / u, psi);
          add(g.a.size() + k * f.cols + j, static_cast<long double>(g(i, k)) / u, psi);
        }
      }
  out.q = detail::finite(q);
  out.objective = detail::finite(loss);
  for (std::size_t h = 0; h < n; ++h) {
    const auto x = h < g.a.size() ? g.a[h] : f.a[h - g.a.size()];
    if (norm2[h] > 0 && (x > 0 || score[h] > 0))
      out.stationarity = std::max(out.stationarity, detail::finite(std::abs(score[h]) / std::sqrt(norm2[h])));
  }
  for (std::size_t k = 0; k < f.rows; ++k)
    if (!detail::norm(f.row(k)) || !detail::norm(g.column(k))) ++out.inactive;
  return out;
}

struct Fit {
  Factors model;
  Diagnostics diagnostics;
  Values losses; // initialization and each full sweep
  bool converged = false;
};

inline Fit factorize(const Panel& p, Rectangular start, const Options& options = {}) {
  detail::profiles(start);
  if (!options.sweeps || !(options.huber > 0 && options.tolerance > 0 && std::isfinite(options.tolerance)) ||
      start.cols != p.species() || start.rows > std::min(p.species(), p.samples()))
    throw std::invalid_argument("receptor: invalid options or initial profiles");
  for (std::size_t k = 0; k < start.rows; ++k)
    if (!detail::norm(start.row(k))) throw std::invalid_argument("receptor: empty initial profile");
  for (std::size_t j = 0; j < p.species(); ++j) {
    bool any = false;
    for (std::size_t i = 0; i < p.samples(); ++i)
      any |= p.has(i, j);
    if (!any) throw std::invalid_argument("receptor: no observations for a species");
  }
  Fit result;
  auto& model = result.model;
  model = {Rectangular(p.samples(), start.rows), std::move(start)};
  detail::normalize(model);
  detail::update(p, model, true, std::numeric_limits<double>::infinity());
  const auto record = [&] {
    result.diagnostics = assess(p, model, options.huber);
    const auto value = result.diagnostics.objective;
    if (!result.losses.empty() && value > result.losses.back() + 1e-10 * (1 + result.losses.back()))
      throw std::runtime_error("receptor: numerical increase in objective");
    result.losses.push_back(value);
    result.converged = result.diagnostics.stationarity <= options.tolerance;
  };
  record();
  double step = 1;
  for (std::size_t iter = 0; iter < options.sweeps && !result.converged; ++iter) {
    Factors previous;
    if (options.accelerate) previous = model;
    detail::update(p, model, false, options.huber);
    detail::normalize(model);
    detail::update(p, model, true, options.huber);
    record();
    // Test a projected extrapolation of the normalized factors. Only
    // accept strict improvement and retain the ordinary sweep otherwise.
    if (options.accelerate && !result.converged && iter + 1 < options.sweeps) {
      const auto extend = [&](Values& old, View x) {
        for (std::size_t i = 0; i < x.size(); ++i)
          old[i] = detail::finite(std::max(0.L, static_cast<long double>(x[i]) + step * (x[i] - old[i])));
      };
      extend(previous.profiles.a, model.profiles.a);
      extend(previous.contributions.a, model.contributions.a);
      detail::normalize(previous);
      auto alt = assess(p, previous, options.huber);
      if (alt.objective < result.losses.back() && alt.inactive <= result.diagnostics.inactive) {
        model = std::move(previous);
        result.diagnostics = std::move(alt);
        result.losses.back() = result.diagnostics.objective;
        step = std::min(25., 1.25 * step);
      } else
        step = std::max(.125, .5 * step);
    }
  }
  return result;
}

// Randomized starts respect the tracer units. Keep all fits, including
// inactive factors and runs that reached the sweep limit.
inline std::vector<Fit> starts(const Panel& p, std::size_t rank, std::size_t count, std::uint64_t seed,
                               const Options& options = {}) {
  if (!rank || !count || count > std::numeric_limits<std::uint32_t>::max() ||
      rank > std::numeric_limits<std::uint32_t>::max() || rank > std::min(p.species(), p.samples()))
    throw std::invalid_argument("receptor: invalid rank or number of starts");
  Values scale(p.species());
  for (std::size_t i = 0; i < p.samples(); ++i)
    for (std::size_t j = 0; j < p.species(); ++j)
      if (p.has(i, j)) scale[j] = std::max(scale[j], std::abs(p.concentration()(i, j)));
  std::vector<Fit> out;
  for (std::size_t r = 0; r < count; ++r) {
    calx::random::Stream stream(seed, static_cast<std::uint32_t>(r), static_cast<std::uint32_t>(rank), 0);
    Rectangular f(rank, p.species());
    for (std::size_t j = 0; j < f.cols; ++j)
      for (std::size_t k = 0; k < rank; ++k)
        f(k, j) = (scale[j] ? scale[j] : 1) * stream.uniform();
    out.push_back(factorize(p, std::move(f), options));
  }
  return out;
}
} // namespace air_quality::receptor
