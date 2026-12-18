// Generalized multiband harmonic analysis. See variability/README.md.
#pragma once
#include <astronomy/variability/innovations.hpp>
#include <calx/linalg/qr.hpp>
#include <calx/random/stream.hpp>

#include <map>
#include <numbers>
#include <optional>
#include <utility>

namespace astronomy::variability {
struct Model {
  std::size_t harmonics = 1;
  // Zero enforces identical waveforms. A finite positive scale penalizes
  // departures from the band mean. Infinity fits separate harmonic series.
  double deviation_sigma = std::numeric_limits<double>::infinity();
  bool slopes = false;              // independent linear trends per band
  std::vector<Vector> regressors{}; // columns in observation order
  Noise noise{};
  double rank_tolerance = 1.e-11;
};

struct Band {
  double offset = 0, slope = 0; // at reference epoch, per day
  Vector cosine, sine;          // order 1..H
  // Instantaneous folded curve in cycles, excluding trends and regressors.
  double waveform(double phase) const {
    detail::require(std::isfinite(phase) && cosine.size() == sine.size(), "variability: invalid folded waveform");
    const double theta = 2 * std::numbers::pi * std::remainder(phase, 1.);
    double value = offset;
    for (std::size_t k = 0; k < cosine.size(); ++k)
      value += cosine[k] * std::cos(theta * (k + 1)) + sine[k] * std::sin(theta * (k + 1));
    return value;
  }
};
struct Fit {
  double epoch, frequency, power, chi2, penalty;
  std::optional<double> frequency_error; // local linearized, unpenalized only
  std::vector<Band> bands;
  Vector systematic, fitted, innovations;
};
struct Prediction {
  Vector predicted, standard_error; // one held-out prediction per datum
  double chi2 = 0, log_score = 0;   // sums of joint statistics over holdout groups
  std::size_t groups = 0;
};
struct Search {
  double low, high;      // cycles per day
  std::size_t intervals; // includes both ends as samples
  std::size_t candidates = 5;
  std::size_t trials = 0; // simulate null maxima on exactly this grid
  std::uint64_t seed = 0;
};
struct Sample {
  double frequency;
  std::optional<double> power; // absent at rank-deficient frequencies
};
struct Peak {
  std::size_t index;
  double frequency, power;
  bool bracketed;
};
struct Periodogram {
  std::vector<Sample> grid;
  std::vector<Peak> peaks; // strongest sampled candidates after local refinement
  std::size_t skipped = 0;
  double grid_maximum = 0;
  Vector null_maxima;
  std::size_t exceedances = 0;
  std::optional<double> false_alarm;
};

namespace detail {
namespace la = calx::linalg;
using la::Rectangular;
inline std::size_t product(std::size_t a, std::size_t b) {
  require(!a || b <= std::numeric_limits<std::size_t>::max() / a, "variability: dimension overflow");
  return a * b;
}
inline double sinc(double x) {
  if (std::abs(x) < 1e-4) return 1 + x * x * (x * x / 120. - 1. / 6.);
  return std::sin(x) / x;
}
inline double sinc_prime(double x) {
  if (std::abs(x) < 1e-4) return x * (x * x / 30. - 1. / 3.);
  return (std::cos(x) - sinc(x)) / x;
}
inline double score(const la::Qr& q, const Vector& y, double norm) {
  const auto z = la::apply_qt(q, y);
  const double gain = sumsq(std::span(z).first(q.rank));
  return std::clamp(finite(gain / norm), 0., 1.);
}
} // namespace detail

class Series {
  using Rectangular = calx::linalg::Rectangular;
  using Qr = calx::linalg::Qr;

public:
  Series(std::vector<Observation> data, Model model = {})
      : data_(std::move(data)), model_(std::move(model)), noise_(data_, model_.noise) {
    using detail::require;
    const auto n = data_.size();
    b_ = noise_.bands();
    require(model_.harmonics && model_.harmonics < n && model_.deviation_sigma >= 0 && model_.rank_tolerance > 0 &&
                model_.rank_tolerance < 1,
            "variability: invalid model controls");
    const auto [lo, hi] =
        std::minmax_element(data_.begin(), data_.end(), [](const auto& a, const auto& b) { return a.time < b.time; });
    epoch_ = std::midpoint(lo->time, hi->time);
    span_ = detail::finite(hi->time - lo->time);
    require(span_ > 0, "variability: observation span must be positive");
    const auto h = detail::product(2, model_.harmonics);
    separate_ = model_.deviation_sigma > 0 && b_ > 1;
    p_ = detail::product(separate_ ? b_ : 1, h);
    const auto base = detail::product(b_, model_.slopes ? 2 : 1);
    require(base < n && model_.regressors.size() < n - base, "variability: no degrees of freedom after nuisance fit");
    q_ = base + model_.regressors.size();
    ridge_ = separate_ && std::isfinite(model_.deviation_sigma);
    require((ridge_ ? h : p_) < n - q_, "variability: need residual degrees of freedom");
    if (ridge_) require(p_ <= std::numeric_limits<std::size_t>::max() - n, "variability: excessive regularization size");
    rows_ = n - q_ + (ridge_ ? p_ : 0);
    detail::product(n, q_);
    detail::product(n, p_);
    detail::product(rows_, p_);

    // Unpenalized nuisance design is identical in both hypotheses.
    nuisance_ = Rectangular(n, q_);
    Vector y(n);
    for (std::size_t i = 0; i < n; ++i) {
      const auto& o = data_[i];
      y[i] = o.value;
      nuisance_(i, o.band) = 1;
      if (model_.slopes) nuisance_(i, b_ + o.band) = (o.time - epoch_) / span_;
    }
    for (std::size_t j = 0; j < model_.regressors.size(); ++j) {
      const auto& x = model_.regressors[j];
      require(x.size() == n, "variability: regressor length");
      for (std::size_t i = 0; i < n; ++i) {
        require(std::isfinite(x[i]), "variability: nonfinite regressor");
        nuisance_(i, base + j) = x[i];
      }
    }
    // Remove a fixed, already represented offset for numerical precision
    // on light curves with large baselines. Restore it in fit().
    offset_.resize(b_);
    std::vector<std::size_t> count(b_);
    for (const auto& o : data_) {
      auto& m = offset_[o.band];
      m += (o.value - m) / static_cast<double>(++count[o.band]);
    }
    for (std::size_t i = 0; i < n; ++i)
      y[i] -= offset_[data_[i].band];
    centered_ = y;
    noise_.apply(y);
    Rectangular design(n, q_);
    scale_.resize(q_);
    Vector column(n);
    for (std::size_t j = 0; j < q_; ++j) {
      for (std::size_t i = 0; i < n; ++i)
        column[i] = nuisance_(i, j);
      noise_.apply(column);
      scale_[j] = std::sqrt(detail::sumsq(column));
      require(scale_[j] > 0, "variability: empty nuisance column");
      for (std::size_t i = 0; i < n; ++i)
        design(i, j) = column[i] / scale_[j];
    }
    null_ = calx::linalg::qr(std::move(design), true, model_.rank_tolerance);
    require(null_.rank == q_, "variability: dependent nuisance columns");
    response_ = project(y);
    chi0_ = detail::sumsq(response_);
    require(chi0_ > model_.rank_tolerance * model_.rank_tolerance * detail::sumsq(y),
            "variability: no variation beyond the nuisance model");
  }

  double epoch() const { return epoch_; }
  double span() const { return span_; }
  double null_chi2() const { return chi0_; }
  const Innovations& covariance() const { return noise_; }
  // Squared spectral window for the actual sample midpoints. This
  // diagnostic uses only independent weights, excluding correlated terms.
  double window(double frequency, std::optional<std::size_t> band = {}) const {
    detail::require(std::isfinite(frequency) && (!band || *band < b_), "variability: invalid window argument");
    long double c = 0, s = 0, sum = 0;
    for (const auto& o : data_) {
      if (band && *band != o.band) continue;
      const long double sigma = std::hypot(o.error, model_.noise.jitter.empty() ? 0. : model_.noise.jitter[o.band]);
      const auto w = 1 / (sigma * sigma);
      const auto theta = 2 * std::numbers::pi * std::remainder(detail::finite(frequency * (o.time - epoch_)), 1.);
      c += w * std::cos(theta);
      s += w * std::sin(theta);
      sum += w;
    }
    return detail::finite(static_cast<double>((c / sum) * (c / sum) + (s / sum) * (s / sum)));
  }

  Search grid(double low, double high, double samples_per_cycle = 5) const {
    detail::require(low > 0 && high > low && std::isfinite(high) && samples_per_cycle > 0,
                    "variability: invalid scan bounds or oversampling");
    const auto intervals = std::ceil((high - low) * span_ * model_.harmonics * samples_per_cycle);
    detail::require(intervals > 0 && intervals < static_cast<double>(std::numeric_limits<std::size_t>::max()),
                    "variability: invalid frequency count");
    return {low, high, std::max<std::size_t>(2, static_cast<std::size_t>(intervals))};
  }

  std::optional<double> power(double frequency) const {
    const auto factors = factor(waves(frequency));
    if (!factors) return std::nullopt;
    return detail::score(*factors, response_, chi0_);
  }

  Fit fit(double frequency) const {
    const auto d = waves(frequency);
    const auto factors = factor(d);
    if (!factors) throw std::domain_error("variability: unidentifiable harmonics");
    const auto coeff = calx::linalg::least_squares(*factors, response_);
    Fit result{};
    result.frequency = frequency;
    result.epoch = epoch_;
    result.power = detail::score(*factors, response_, chi0_);
    const auto periodic = calx::linalg::multiply(d, coeff);
    Vector y = centered_;
    for (std::size_t i = 0; i < y.size(); ++i)
      y[i] -= periodic[i];
    noise_.apply(y);
    auto base = calx::linalg::least_squares(null_, y);
    for (std::size_t i = 0; i < q_; ++i)
      base[i] /= scale_[i];
    result.bands.resize(b_);
    for (std::size_t band = 0; band < b_; ++band) {
      auto& x = result.bands[band];
      x.offset = offset_[band] + base[band];
      if (model_.slopes) x.slope = base[b_ + band] / span_;
      const auto start = separate_ ? 2 * model_.harmonics * band : 0;
      for (std::size_t h = 0; h < model_.harmonics; ++h) {
        x.cosine.push_back(coeff[start + 2 * h]);
        x.sine.push_back(coeff[start + 2 * h + 1]);
      }
    }
    result.systematic.assign(base.begin() + static_cast<std::ptrdiff_t>(b_ * (model_.slopes ? 2 : 1)), base.end());
    result.fitted = calx::linalg::multiply(nuisance_, base);
    result.innovations.resize(y.size());
    for (std::size_t i = 0; i < y.size(); ++i) {
      result.fitted[i] += periodic[i];
      result.innovations[i] = centered_[i] - result.fitted[i];
      result.fitted[i] += offset_[data_[i].band];
    }
    noise_.apply(result.innovations);
    result.chi2 = detail::sumsq(result.innovations);
    if (ridge_) {
      for (std::size_t j = 0; j < 2 * model_.harmonics; ++j) {
        double mean = 0;
        for (std::size_t i = j; i < p_; i += 2 * model_.harmonics)
          mean += coeff[i] / b_;
        for (std::size_t i = j; i < p_; i += 2 * model_.harmonics) {
          const auto x = (coeff[i] - mean) / model_.deviation_sigma;
          result.penalty += x * x;
        }
      }
    } else {
      // Profile out all fitted columns from the model derivative. This
      // is local Fisher information for the frequency, conditional on C.
      auto derivative = calx::linalg::multiply(waves(frequency, true), coeff);
      noise_.apply(derivative);
      const auto transformed = calx::linalg::apply_qt(*factors, project(derivative));
      const auto information = detail::sumsq(std::span(transformed).subspan(p_));
      if (information > model_.rank_tolerance * model_.rank_tolerance * detail::sumsq(derivative))
        result.frequency_error = 1 / std::sqrt(information);
    }
    return result;
  }

  Periodogram scan(const Search& query) const;

  // At a fixed frequency and covariance, predict each group from all
  // others. The labels may group whole nights or observing campaigns.
  Prediction holdout(double frequency, std::span<const std::size_t> group) const {
    detail::require(group.size() == data_.size(), "variability: one holdout label per observation");
    std::map<std::size_t, std::vector<std::size_t>> indices;
    for (std::size_t i = 0; i < group.size(); ++i)
      indices[group[i]].push_back(i);
    detail::require(indices.size() > 1, "variability: need multiple groups");
    const auto qr = factor(waves(frequency));
    if (!qr) throw std::domain_error("variability: unidentifiable harmonics");
    const auto residual = calx::linalg::apply_qt(*qr, response_);
    const auto tail = std::span(residual).subspan(p_);
    Prediction result;
    result.predicted.resize(group.size());
    result.standard_error.resize(group.size());
    result.groups = indices.size();
    for (const auto& [label, set] : indices) {
      // Regress the full model residual on the projected indicator
      // columns for this group. Their coefficients equal y_g - E[y_g|y_-g].
      if (set.size() > tail.size()) throw std::domain_error("variability: insufficient training rows");
      detail::product(tail.size(), set.size());
      Rectangular columns(tail.size(), set.size());
      Vector scales(set.size());
      for (std::size_t j = 0; j < set.size(); ++j) {
        Vector v(group.size());
        v[set[j]] = 1;
        noise_.apply(v);
        scales[j] = std::sqrt(detail::sumsq(v));
        const auto w = calx::linalg::apply_qt(*qr, project(v));
        for (std::size_t i = 0; i < tail.size(); ++i)
          columns(i, j) = w[i + p_] / scales[j];
      }
      const auto subset = calx::linalg::qr(std::move(columns), true, model_.rank_tolerance);
      if (subset.rank < set.size() || subset.factors(set.size() - 1, set.size() - 1) <= model_.rank_tolerance)
        throw std::domain_error("variability: withholding this group leaves an unidentified model");
      const auto delta = calx::linalg::least_squares(subset, tail);
      const auto covariance = calx::linalg::normal_inverse(subset);
      const auto errors = calx::linalg::apply_qt(subset, tail);
      const auto chi2 = detail::sumsq(std::span(errors).first(set.size()));
      result.chi2 += chi2;
      result.log_score -= .5 * (chi2 + set.size() * std::log(2 * std::numbers::pi));
      for (std::size_t j = 0; j < set.size(); ++j) {
        const auto i = set[j];
        result.predicted[i] = detail::finite(data_[i].value - delta[j] / scales[j]);
        result.standard_error[i] = detail::finite(std::sqrt(covariance(j, j)) / scales[j]);
        result.log_score += std::log(scales[j]) + std::log(subset.factors(j, j));
      }
    }
    return result;
  }

private:
  std::vector<Observation> data_;
  Model model_;
  Innovations noise_;
  std::size_t b_ = 0, p_ = 0, q_ = 0, rows_ = 0;
  bool separate_ = false, ridge_ = false;
  double epoch_ = 0, span_ = 0, chi0_ = 0;
  Rectangular nuisance_;
  Qr null_;
  Vector offset_, scale_, centered_, response_;

  Vector project(const Vector& whitened) const {
    const auto full = calx::linalg::apply_qt(null_, whitened);
    Vector out(full.begin() + static_cast<std::ptrdiff_t>(q_), full.end());
    out.resize(rows_); // zeros on prior rows
    return out;
  }

  Rectangular waves(double frequency, bool derivative = false) const {
    detail::require(frequency > 0 && std::isfinite(frequency), "variability: invalid frequency");
    Rectangular d(data_.size(), p_);
    constexpr double pi = std::numbers::pi;
    for (std::size_t i = 0; i < data_.size(); ++i) {
      const auto& o = data_[i];
      const double time = o.time - epoch_;
      const auto start = separate_ ? 2 * model_.harmonics * o.band : 0;
      for (std::size_t h = 1; h <= model_.harmonics; ++h) {
        const auto rate = frequency * h;
        const auto phase = 2 * pi * std::remainder(detail::finite(time * rate), 1.);
        const auto x = detail::finite(pi * rate * o.duration);
        const auto c = std::cos(phase), s = std::sin(phase), window = detail::sinc(x);
        const auto j = start + 2 * (h - 1);
        if (derivative) {
          const auto dw = pi * h * o.duration * detail::sinc_prime(x);
          const auto angular = 2 * pi * h * time * window;
          d(i, j) = dw * c - angular * s;
          d(i, j + 1) = dw * s + angular * c;
        } else {
          d(i, j) = window * c;
          d(i, j + 1) = window * s;
        }
      }
    }
    return d;
  }

  // Projecting both the response and candidate columns off the same
  // nuisance model is algebraically equivalent to a joint fit.
  std::optional<Qr> factor(const Rectangular& design) const {
    Rectangular d(rows_, p_);
    Vector column(data_.size());
    for (std::size_t j = 0; j < p_; ++j) {
      for (std::size_t i = 0; i < data_.size(); ++i)
        column[i] = design(i, j);
      noise_.apply(column);
      const auto projected = project(column);
      for (std::size_t i = 0; i < data_.size() - q_; ++i)
        d(i, j) = projected[i];
    }
    if (ridge_) {
      const auto block = 2 * model_.harmonics;
      const auto lambda = detail::finite(1 / model_.deviation_sigma);
      for (std::size_t j = 0; j < p_; ++j) {
        const auto row = data_.size() - q_ + j;
        for (std::size_t k = j % block; k < p_; k += block)
          d(row, k) = lambda * ((k == j ? 1. : 0.) - 1. / b_);
      }
    }
    auto result = calx::linalg::qr(std::move(d), true, model_.rank_tolerance);
    // If every sinusoidal column vanishes after averaging or projection,
    // a relative rank test alone could promote roundoff into a signal.
    const auto min_scale = *std::min_element(scale_.begin(), scale_.begin() + static_cast<std::ptrdiff_t>(b_));
    if (result.rank < p_ || result.factors(p_ - 1, p_ - 1) <= model_.rank_tolerance * min_scale) return std::nullopt;
    return result;
  }
};

inline Periodogram Series::scan(const Search& query) const {
  using detail::require;
  require(query.low > 0 && query.high > query.low && std::isfinite(query.high) && query.intervals >= 2 &&
              query.intervals < std::numeric_limits<std::size_t>::max() && query.candidates > 0,
          "variability: invalid search");
  require(query.trials <= std::numeric_limits<std::uint32_t>::max(), "variability: too many trials");
  detail::product(rows_, query.trials);
  Periodogram result;
  result.grid.reserve(query.intervals + 1);
  // Under the null, the trailing coordinates of Q^T W y are independent
  // N(0,1). Retain each simulated series across the *entire* frequency
  // grid to preserve correlations between nearby peaks and aliases.
  std::vector<Vector> simulated;
  Vector norms(query.trials);
  result.null_maxima.resize(query.trials);
  for (std::size_t i = 0; i < query.trials; ++i) {
    calx::random::Stream random(query.seed, 0, 0, static_cast<std::uint32_t>(i));
    Vector y(rows_);
    for (std::size_t k = 0; k < data_.size() - q_; ++k)
      y[k] = random.normal();
    norms[i] = detail::sumsq(y);
    simulated.push_back(std::move(y));
  }
  for (std::size_t i = 0; i <= query.intervals; ++i) {
    const double f = std::lerp(query.low, query.high, static_cast<double>(i) / query.intervals);
    require(!i || f > result.grid.back().frequency, "variability: collapsed frequency spacing");
    const auto qr = factor(waves(f));
    if (!qr) {
      result.grid.push_back({f, std::nullopt});
      ++result.skipped;
      continue;
    }
    const auto p = detail::score(*qr, response_, chi0_);
    result.grid.push_back({f, p});
    result.grid_maximum = std::max(result.grid_maximum, p);
    for (std::size_t j = 0; j < query.trials; ++j)
      result.null_maxima[j] = std::max(result.null_maxima[j], detail::score(*qr, simulated[j], norms[j]));
  }
  if (result.skipped == result.grid.size()) throw std::domain_error("variability: no identifiable trial frequencies");
  if (query.trials) {
    for (double x : result.null_maxima)
      if (x >= result.grid_maximum) ++result.exceedances;
    result.false_alarm = (1. + result.exceedances) / (1. + query.trials);
  }

  // Rank local maxima on the sampled grid before refining. Include
  // endpoints and mark peaks that abut a search boundary or rank gap.
  const auto& grid = result.grid;
  for (std::size_t i = 0; i < grid.size(); ++i) {
    if (!grid[i].power) continue;
    const bool left = i && grid[i - 1].power.has_value(), right = i + 1 < grid.size() && grid[i + 1].power.has_value();
    const double p = *grid[i].power;
    if ((!left || p > *grid[i - 1].power) && (!right || p >= *grid[i + 1].power))
      result.peaks.push_back({i, grid[i].frequency, p, left && right});
  }
  const auto better = [](const Peak& a, const Peak& b) { return a.power > b.power; };
  std::stable_sort(result.peaks.begin(), result.peaks.end(), better);
  if (result.peaks.size() > query.candidates) result.peaks.resize(query.candidates);
  for (auto& peak : result.peaks) {
    if (!peak.bracketed) continue;
    double a = grid[peak.index - 1].frequency, b = grid[peak.index + 1].frequency;
    constexpr double step = .3819660112501051;
    double x = std::lerp(a, b, step), y = std::lerp(b, a, step);
    const auto evaluate = [&](double f) {
      const auto p = power(f);
      if (!p) {
        peak.bracketed = false;
        return -1.;
      }
      if (*p > peak.power) {
        peak.power = *p;
        peak.frequency = f;
      }
      return *p;
    };
    double u = evaluate(x), v = evaluate(y);
    for (int it = 0; it < 64 && peak.bracketed && a < x && x < y && y < b; ++it) {
      if (u < v) {
        a = x;
        x = y;
        u = v;
        y = std::lerp(b, a, step);
        v = evaluate(y);
      } else {
        b = y;
        y = x;
        v = u;
        x = std::lerp(a, b, step);
        u = evaluate(x);
      }
    }
  }
  std::stable_sort(result.peaks.begin(), result.peaks.end(), better);
  return result;
}

} // namespace astronomy::variability
