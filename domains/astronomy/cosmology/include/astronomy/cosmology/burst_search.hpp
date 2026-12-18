// Incoherent cold-plasma delay search on calibrated, channelized intensities.
// Each sample is an average over a time bin. Times in ms, frequencies in GHz.
// See cosmology/dispersion.md for the reference convention and selection effects.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <physis/gravitation/universe.hpp>
#include <physis/units/constants.hpp>

namespace astronomy::cosmology::frb {

// Classical electron radius in metres (CODATA 2018). DM in pc cm^-3.
inline constexpr double delay_constant = 2.8179403262e-15 * physis::units::si::speed_of_light *
                                         physis::gravitation::megaparsec * 1e-15 / (2 * std::numbers::pi);

inline double delay_ms(double dm, double frequency, double reference = std::numeric_limits<double>::infinity()) {
  if (!(std::isfinite(dm) && frequency > 0 && std::isfinite(frequency) && reference > 0))
    throw std::invalid_argument("plasma delay: invalid column or frequency");
  const double v = delay_constant * dm * (1 / frequency - 1 / reference) * (1 / frequency + 1 / reference);
  if (!std::isfinite(v)) throw std::domain_error("plasma delay: overflow");
  return v;
}

struct Arrival {
  double ghz, time_ms, sigma_ms;
};

struct ArrivalFit {
  double dm, time_ms; // arrival at the requested reference, infinity by default
  double dm_variance, time_variance, covariance;
  double chi_squared;
  std::size_t residual_dof;
};

// Inverse-variance weighted fit of delay versus inverse squared frequency.
// Keep the signed slope for null tests. The input uncertainties are absolute.
inline ArrivalFit fit_arrivals(std::span<const Arrival> channels,
                               double reference = std::numeric_limits<double>::infinity()) {
  if (channels.size() < 2) throw std::invalid_argument("burst timing: need two frequencies");
  long double sum = 0, x = 0, y = 0, xx = 0, xy = 0;
  for (const auto& a : channels) {
    if (!(a.sigma_ms > 0 && std::isfinite(a.sigma_ms) && std::isfinite(a.time_ms)))
      throw std::invalid_argument("burst timing: invalid timing or uncertainty");
    const long double w = 1.L / a.sigma_ms / a.sigma_ms, dx = delay_ms(1, a.ghz, reference) - x, dy = a.time_ms - y;
    const long double old = sum;
    sum += w;
    x += w / sum * dx;
    y += w / sum * dy;
    xx += old / sum * w * dx * dx;
    xy += old / sum * w * dx * dy;
  }
  if (!(xx > 0)) throw std::domain_error("burst timing: unresolved frequency span");
  const long double dm = xy / xx;
  long double chi = 0;
  for (const auto& a : channels) {
    const long double r = (a.time_ms - y - dm * (delay_ms(1, a.ghz, reference) - x)) / a.sigma_ms;
    chi += r * r;
  }
  ArrivalFit result{double(dm),      double(y - dm * x), double(1 / xx),     double(1 / sum + x * x / xx),
                    double(-x / xx), double(chi),        channels.size() - 2};
  if (!(result.dm_variance > 0 && result.time_variance > 0 && std::isfinite(result.dm_variance) &&
        std::isfinite(result.time_variance) && std::isfinite(result.dm) && std::isfinite(result.time_ms) &&
        std::isfinite(result.covariance) && std::isfinite(result.chi_squared)))
    throw std::domain_error("burst timing: ill-conditioned fit");
  return result;
}

struct RadioChannel {
  double ghz;
  std::vector<double> intensity;
  std::vector<double> weight; // inverse variance, zero masks a bin, empty means uniform unit weights
};

struct Pulse {
  double dm, start_ms, width_ms, amplitude, amplitude_sigma, snr;
  std::size_t channels;
};

class BurstSearch {
public:
  BurstSearch(std::span<const RadioChannel> data, double cadence_ms, std::size_t minimum_channels = 2)
      : cadence_(cadence_ms), minimum_(minimum_channels) {
    if (!(cadence_ > 0 && std::isfinite(cadence_) && minimum_ >= 2 && data.size() >= minimum_))
      throw std::invalid_argument("burst search: invalid cadence or minimum channel count");
    bins_ = data.front().intensity.size();
    if (bins_ < 2 || !std::isfinite(bins_ * cadence_)) throw std::invalid_argument("burst search: invalid duration");
    for (const auto& d : data) {
      if (!(d.ghz > 0 && std::isfinite(d.ghz) && d.intensity.size() == bins_ &&
            (d.weight.empty() || d.weight.size() == bins_)))
        throw std::invalid_argument("burst search: inconsistent channel");
      Profile p{d.ghz, std::vector<Sums>(bins_ + 1)};
      double offset = 0;
      for (std::size_t i = 0; i < bins_; ++i) {
        const double w = d.weight.empty() ? 1 : d.weight[i];
        if (!(w >= 0 && std::isfinite(w) && (w == 0 || std::isfinite(d.intensity[i]))))
          throw std::invalid_argument("burst search: invalid sample or inverse variance");
        p.prefix[i + 1] = p.prefix[i];
        if (w == 0) continue;
        if (p.prefix[i].weight == 0) offset = d.intensity[i];
        p.prefix[i + 1].weight += w;
        p.prefix[i + 1].signal += static_cast<long double>(w) * (d.intensity[i] - static_cast<long double>(offset));
      }
      if (p.prefix.back().weight > 0) {
        reference_ = std::max(reference_, d.ghz);
        profiles_.push_back(std::move(p));
      }
    }
  }

  double reference_ghz() const { return reference_; }

  // Profile an independent constant baseline per channel. Only complete
  // pulse windows count, with masked samples omitted inside each window.
  std::optional<Pulse> evaluate(double dm, double start_ms, double width_ms) const {
    if (!(dm >= 0 && std::isfinite(dm) && start_ms >= 0 && std::isfinite(start_ms) && width_ms > 0 &&
          std::isfinite(width_ms)))
      throw std::invalid_argument("burst search: invalid trial");
    long double numerator = 0, information = 0;
    std::size_t count = 0;
    double lowest = reference_, highest = 0;
    for (const auto& p : profiles_) {
      // A rounded bin edge can otherwise give an entirely masked window a
      // tiny nonzero template with a finite (and possibly large) score.
      const auto edge = [](double x) {
        const double nearest = std::round(x);
        return std::abs(x - nearest) <= 8 * std::numeric_limits<double>::epsilon() * std::max(1., x) ? nearest : x;
      };
      const double first_bin = (start_ms + delay_ms(dm, p.ghz, reference_)) / cadence_;
      const double start = edge(first_bin), end = edge(first_bin + width_ms / cadence_);
      if (!(end <= bins_ && end > start)) continue;
      const auto first = static_cast<std::size_t>(start);
      const auto last = static_cast<std::size_t>(std::ceil(end)) - 1;
      long double wm = 0, wmm = 0, wmy = 0;
      const auto piece = [&](std::size_t i, std::size_t j, double m) {
        const auto w = p.prefix[j].weight - p.prefix[i].weight;
        wm += m * w;
        wmm += m * m * w;
        wmy += m * (p.prefix[j].signal - p.prefix[i].signal);
      };
      if (first == last)
        piece(first, first + 1, end - start);
      else {
        piece(first, first + 1, first + 1 - start);
        piece(first + 1, last, 1);
        piece(last, last + 1, end - last);
      }
      const auto& all = p.prefix.back();
      const auto b = wmm - wm * wm / all.weight;
      if (!(b > 64 * std::numeric_limits<double>::epsilon() * wmm)) continue;
      information += b;
      numerator += wmy - wm * all.signal / all.weight;
      ++count;
      lowest = std::min(lowest, p.ghz);
      highest = std::max(highest, p.ghz);
    }
    if (count < minimum_ || lowest == highest) return std::nullopt;
    const long double sigma = 1 / std::sqrt(information);
    return Pulse{dm, start_ms, width_ms, double(numerator / information), double(sigma), double(numerator * sigma), count};
  }

  // Keep the maximum signed local S/N per DM. Null entries have no admissible trial.
  std::vector<std::optional<Pulse>> scan(std::span<const double> trials, std::span<const double> widths_ms,
                                         std::size_t phases = 1) const {
    if (trials.empty() || widths_ms.empty() || phases == 0) throw std::invalid_argument("burst search: empty search grid");
    std::vector<std::optional<Pulse>> result;
    for (double dm : trials) {
      std::optional<Pulse> best;
      for (double width : widths_ms)
        for (std::size_t i = 0; i < bins_; ++i)
          for (std::size_t phase = 0; phase < phases; ++phase) {
            const auto pulse = evaluate(dm, (i + double(phase) / phases) * cadence_, width);
            if (pulse && (!best || pulse->snr > best->snr)) best = pulse;
          }
      result.push_back(best);
    }
    return result;
  }

private:
  struct Sums {
    long double weight = 0, signal = 0;
  };
  struct Profile {
    double ghz;
    std::vector<Sums> prefix;
  };
  double cadence_, reference_ = 0;
  std::size_t minimum_, bins_;
  std::vector<Profile> profiles_;
};

} // namespace astronomy::cosmology::frb
