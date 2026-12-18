// Seasonal trajectory ensembles for offline reconstruction. Rows of the
// input are consecutive months. Rows of the output are requested signals.
#pragma once
#include <tyche/assimilation/local.hpp>
#include <cstdint>
#include <optional>

namespace climate::reconstruction {
using tyche::assimilation::Matrix;
using tyche::assimilation::Rectangular;
using tyche::assimilation::Vector;

struct Term {
  size_t column;
  int lag = 0; // signed month relative to the anchor, positive means later
  double coefficient = 1;
};
using Signal = std::vector<Term>;

namespace detail {
inline void require(bool condition, const char* what) {
  if (!condition) throw std::invalid_argument(what);
}
inline void layout(const Rectangular& x) {
  require(x.cols && x.rows && x.a.size() % x.cols == 0 && x.a.size() / x.cols == x.rows,
          "reconstruction: inconsistent matrix layout");
}
inline double number(long double x) {
  if (!(std::abs(x) <= std::numeric_limits<double>::max())) throw std::overflow_error("reconstruction: nonfinite result");
  return static_cast<double>(x);
}
inline void check(std::span<const Signal> signals, size_t n) {
  require(!signals.empty(), "reconstruction: empty query");
  for (const auto& signal : signals) {
    require(!signal.empty(), "reconstruction: empty signal");
    for (auto term : signal)
      require(term.column < n && std::isfinite(term.coefficient) && term.coefficient != 0,
              "reconstruction: invalid signal term");
  }
}
inline std::optional<double> evaluate(const Rectangular& data, size_t anchor, const Signal& signal, size_t begin,
                                      size_t end) {
  long double value = 0;
  for (auto term : signal) {
    const auto k = static_cast<int64_t>(term.lag);
    if ((k < 0 && size_t(-k) > anchor - begin) || (k >= 0 && size_t(k) >= end - anchor)) return std::nullopt;
    const size_t row = k < 0 ? anchor - size_t(-k) : anchor + size_t(k);
    const double x = data(row, term.column);
    if (std::isnan(x)) return std::nullopt;
    require(std::isfinite(x), "reconstruction: infinite archive value");
    value += static_cast<long double>(term.coefficient) * x;
  }
  return number(value);
}
} // namespace detail

// For live operation, end is the first month unavailable at issue time.
// For historical scoring, pass a separate evaluation window.
inline std::vector<std::optional<double>> sample(const Rectangular& data, size_t anchor, std::span<const Signal> signals,
                                                 size_t begin, size_t end) {
  detail::layout(data);
  detail::check(signals, data.cols);
  detail::require(begin <= anchor && anchor < end && end <= data.rows, "reconstruction: issue window");
  std::vector<std::optional<double>> out;
  for (const auto& signal : signals)
    out.push_back(detail::evaluate(data, anchor, signal, begin, end));
  return out;
}

struct Trajectories {
  Rectangular targets, predictions;
  std::vector<size_t> anchors; // zero-based months retained jointly
  size_t omitted = 0;
};

// select anchors congruent to phase modulo 12 relative to the first
// data row. Every input month of a retained trajectory lies in [begin,end).
inline Trajectories seasonal(const Rectangular& data, size_t begin, size_t end, size_t phase,
                             std::span<const Signal> targets, std::span<const Signal> observations) {
  detail::layout(data);
  detail::check(targets, data.cols);
  detail::check(observations, data.cols);
  detail::require(phase < 12 && begin < end && end <= data.rows, "reconstruction: seasonal window");
  Trajectories out;
  std::vector<Vector> rows(targets.size() + observations.size());
  for (size_t t = begin; t < end; ++t) {
    if (t % 12 != phase) continue;
    Vector member;
    for (const auto& query : {targets, observations})
      for (const auto& signal : query) {
        auto value = detail::evaluate(data, t, signal, begin, end);
        if (value) member.push_back(*value);
      }
    if (member.size() != rows.size()) {
      ++out.omitted;
      continue;
    }
    out.anchors.push_back(t);
    for (size_t i = 0; i < member.size(); ++i)
      rows[i].push_back(member[i]);
  }
  const size_t n = out.anchors.size();
  detail::require(n >= 2, "reconstruction: fewer than two complete trajectories");
  out.targets = Rectangular(targets.size(), n);
  out.predictions = Rectangular(observations.size(), n);
  for (size_t i = 0; i < rows.size(); ++i)
    for (size_t j = 0; j < n; ++j) {
      if (i < targets.size())
        out.targets(i, j) = rows[i][j];
      else
        out.predictions(i - targets.size(), j) = rows[i][j];
    }
  return out;
}

// Build a correlated observation block. Keep the original sensor numbers
// even if the deployment or the available readings change each month.
inline tyche::assimilation::Reports reports(const Trajectories& t, const Matrix& error,
                                            std::span<const std::optional<double>> readings,
                                            std::span<const size_t> deployed) {
  const size_t m = t.predictions.rows;
  detail::require(error.n == m && readings.size() == m, "reconstruction: inconsistent observation count");
  tyche::assimilation::Reports out{t.predictions, Vector(m), error, Vector(m)};
  std::vector<bool> seen(m);
  for (size_t i : deployed) {
    detail::require(i < m && !seen[i], "reconstruction: invalid deployment");
    seen[i] = true;
    if (readings[i]) {
      detail::require(std::isfinite(*readings[i]), "reconstruction: nonfinite reading");
      out.observed[i] = *readings[i];
      out.reliability[i] = 1;
    }
  }
  return out;
}
} // namespace climate::reconstruction
