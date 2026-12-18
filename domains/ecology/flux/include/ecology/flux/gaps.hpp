// Gap filling and carbon budgets on a complete local-standard-time grid.
// Donor searches are retrospective and never use another imputation.
#pragma once
#include "exchange.hpp"
#include <array>
#include <utility>

namespace ecology::flux {
enum class Source { observed, matched, model, unresolved };
struct Match {
  double temperature = 2.5, light = 50.;
  std::vector<unsigned> windows{7, 14, 28}; // symmetric radii in days
  std::size_t minimum = 8, days = 3;
};
struct Slot {
  Screen status = Screen::missing;
  Source source = Source::unresolved;
  std::optional<Response> model;
  Reading net;    // retained exchange, matched residual correction, or model
  Reading direct; // same donors without the model correction
  std::size_t count = 0, days = 0;
  unsigned radius = 0;
  Reading cluster_se; // within-window uncertainty of the mean correction
};
struct Series {
  unsigned minutes;
  std::vector<Slot> slots;
};

inline Series reconstruct(std::span<const Record> data, unsigned minutes, const Partition& model, double threshold,
                          const Match& match = {}) {
  using namespace detail;
  using namespace std::chrono;
  require(!data.empty(), "flux: empty time series");
  carbon_per_interval(minutes);
  validate(model);
  require(match.temperature >= 0 && std::isfinite(match.temperature) && match.light >= 0 && std::isfinite(match.light) &&
              match.minimum > 0 && match.days > 0,
          "flux: invalid donor rule");
  unsigned previous = 0;
  for (auto radius : match.windows) {
    require(radius > previous && radius <= std::numeric_limits<std::size_t>::max() / (1440 / minutes),
            "flux: windows must have increasing positive radii");
    previous = radius;
  }
  Series result{minutes, std::vector<Slot>(data.size())};
  for (std::size_t i = 0; i < data.size(); ++i) {
    auto& slot = result.slots[i];
    const auto& x = data[i];
    phase(x.start);
    require(!i || x.start - data[i - 1].start == std::chrono::minutes(minutes),
            "flux: irregular grid, supply all missing slots");
    slot.status = screen(x, threshold);
    if (x.light && x.temperature) slot.model = predict(model, x.start, *x.temperature, *x.light);
    if (slot.status == Screen::kept) {
      slot.net = slot.direct = x.exchange;
      slot.source = Source::observed;
    } else if (slot.model) {
      slot.net = slot.direct = slot.model->net();
      slot.source = Source::model;
    }
  }
  std::vector<std::pair<long double, std::size_t>> clusters;
  for (std::size_t i = 0; i < data.size(); ++i) {
    auto& slot = result.slots[i];
    if (slot.source != Source::model) continue;
    const auto& x = data[i];
    for (auto radius : match.windows) {
      const auto r = std::size_t(radius) * (1440 / minutes);
      const auto left = i - std::min(i, r), right = i + std::min(data.size() - i - 1, r);
      clusters.clear();
      std::size_t n = 0;
      long double observed = 0, residual = 0;
      sys_days last{};
      for (std::size_t j = left; j <= right; ++j) {
        const auto& donor = result.slots[j];
        if (donor.source != Source::observed || !donor.model) continue;
        const auto& y = data[j];
        if ((*y.light <= model.night) != (*x.light <= model.night) || std::abs(*y.light - *x.light) > match.light ||
            std::abs(*y.temperature - *x.temperature) > match.temperature)
          continue;
        const auto day = floor<days>(y.start);
        if (clusters.empty() || day != last) clusters.emplace_back();
        last = day;
        const long double delta = static_cast<long double>(*y.exchange) - donor.model->net();
        clusters.back().first += delta;
        ++clusters.back().second;
        observed += *y.exchange;
        residual += delta;
        ++n;
      }
      if (n < match.minimum || clusters.size() < match.days) continue;
      const auto mean = residual / n;
      slot.source = Source::matched;
      slot.net = finite(double(slot.model->net() + mean));
      slot.direct = finite(double(observed / n));
      slot.count = n;
      slot.days = clusters.size();
      slot.radius = radius;
      if (slot.days >= 2) {
        long double variance = 0;
        for (auto [value, size] : clusters) {
          const auto u = (value - size * mean) / n;
          variance += u * u;
        }
        slot.cluster_se = finite(double(std::sqrt(variance * slot.days / (slot.days - 1))));
      }
      break;
    }
  }
  return result;
}

// Day-to-day repeatability at comparable weather and the same clock
// time. Greedy chronological pairing, so no observation appears twice.
struct Repeatability {
  std::size_t pairs = 0;
  Reading mean_change, sigma, residual_sigma;
};
struct PairedDays {
  Repeatability dark, lit;
};
inline PairedDays paired_days(std::span<const Record> data, unsigned minutes, const Partition& model, double threshold,
                              double temperature = 2.5, double light = 50.) {
  auto s = reconstruct(data, minutes, model, threshold, {temperature, light, {}});
  const std::size_t day = 1440 / minutes;
  std::vector<bool> used(data.size());
  struct Changes {
    std::size_t n = 0;
    long double raw = 0, adjusted = 0, a = 0, b = 0;
    void add(long double value, long double residual) {
      ++n;
      const auto dx = value - raw, dy = residual - adjusted;
      raw += dx / n;
      adjusted += dy / n;
      a += dx * (value - raw);
      b += dy * (residual - adjusted);
    }
    Repeatability finish() const {
      Repeatability result;
      result.pairs = n;
      if (n) result.mean_change = detail::finite(double(raw));
      if (n > 1) {
        result.sigma = detail::finite(double(std::sqrt(a / (n - 1) / 2)));
        result.residual_sigma = detail::finite(double(std::sqrt(b / (n - 1) / 2)));
      }
      return result;
    }
  };
  Changes dark, lit;
  for (std::size_t j = day; j < data.size(); ++j) {
    const auto i = j - day;
    const auto& a = s.slots[i];
    const auto& b = s.slots[j];
    if (used[i] || a.source != Source::observed || b.source != Source::observed || !a.model || !b.model) continue;
    if ((*data[i].light <= model.night) != (*data[j].light <= model.night) ||
        std::abs(*data[i].temperature - *data[j].temperature) > temperature ||
        std::abs(*data[i].light - *data[j].light) > light)
      continue;
    const long double delta = static_cast<long double>(*b.net) - *a.net;
    (*data[i].light <= model.night ? dark : lit).add(delta, delta + a.model->net() - b.model->net());
    used[j] = true;
  }
  return {dark.finish(), lit.finish()};
}

struct Budget {
  std::size_t observed = 0, matched = 0, modeled = 0, unresolved = 0, longest_gap = 0;
  double observed_carbon = 0, filled_carbon = 0;
  Reading net, direct;                     // full-period totals only on complete reconstruction
  Reading respiration, uptake, correction; // full-period model and explicit disagreement
  double shift_per_unit = 0;               // g C m^-2 for a +1 shift in the mean filled rate
};
inline Budget budget(const Series& s) {
  using namespace detail;
  require(!s.slots.empty(), "flux: empty carbon budget");
  const auto factor = carbon_per_interval(s.minutes);
  Budget out;
  long double observed = 0, filled = 0, direct = 0, r = 0, p = 0;
  bool complete = true;
  std::size_t gap = 0;
  for (const auto& t : s.slots) {
    require(bool(t.net) == bool(t.direct) && bool(t.net) == (t.source != Source::unresolved), "flux: inconsistent slot");
    if (t.source == Source::observed) {
      ++out.observed;
      gap = 0;
      observed += *t.net;
    } else {
      out.longest_gap = std::max(out.longest_gap, ++gap);
      if (t.source == Source::unresolved)
        ++out.unresolved;
      else {
        if (t.source == Source::matched)
          ++out.matched;
        else
          ++out.modeled;
        filled += *t.net;
      }
    }
    if (t.direct) direct += *t.direct;
    if (t.model) {
      r += t.model->respiration;
      p += t.model->uptake;
    } else
      complete = false;
  }
  out.observed_carbon = finite(double(observed * factor));
  out.filled_carbon = finite(double(filled * factor));
  out.shift_per_unit = finite((out.matched + out.modeled) * factor);
  if (!out.unresolved) {
    out.net = finite(double((observed + filled) * factor));
    out.direct = finite(double(direct * factor));
  }
  if (complete) {
    out.respiration = finite(double(r * factor));
    out.uptake = finite(double(p * factor));
    if (out.net) out.correction = finite(double((observed + filled - r + p) * factor));
  }
  return out;
}

// Each validation unit is a block, scored only where a benchmark
// observation exists. No independence between slots in a block is needed.
struct Block {
  std::size_t count;
  double observed, predicted, sum_squares; // sums in flux-rate units
  double error() const {
    detail::require(count > 0, "flux: empty validation block");
    return detail::finite((predicted - observed) / count);
  }
};
inline Block score(std::span<const double> observed, std::span<const double> predicted) {
  detail::require(!observed.empty() && observed.size() == predicted.size(), "flux: invalid reference support");
  long double a = 0, b = 0, c = 0;
  for (std::size_t i = 0; i < observed.size(); ++i) {
    const auto diff = static_cast<long double>(observed[i]) - predicted[i];
    a += observed[i];
    b += predicted[i];
    c += diff * diff;
  }
  return {observed.size(), detail::finite(double(a)), detail::finite(double(b)), detail::finite(double(c))};
}
struct Calibration {
  std::size_t blocks, rank;
  Reading radius; // absent when calibration would require an infinite cutoff
  std::pair<double, double> carbon_interval(double predicted_sum, std::size_t slots, unsigned minutes) const {
    detail::require(radius && slots, "flux: unavailable block interval");
    const auto factor = carbon_per_interval(minutes);
    return {detail::finite((predicted_sum - *radius * slots) * factor),
            detail::finite((predicted_sum + *radius * slots) * factor)};
  }
};
// Split conformal rank applied to absolute block mean error. Its marginal
// coverage guarantee requires exchangeable blocks and fixed model choices.
inline Calibration calibrate(std::span<const Block> sample, double coverage) {
  detail::require(!sample.empty() && coverage > 0 && coverage < 1, "flux: invalid block calibration");
  Vector errors;
  for (auto b : sample)
    errors.push_back(std::abs(b.error()));
  const auto n = sample.size();
  const auto k = std::size_t(std::ceil(coverage * (n + 1)));
  if (k > n) return {n, k, {}};
  std::nth_element(errors.begin(), errors.begin() + k - 1, errors.end());
  return {n, k, errors[k - 1]};
}
} // namespace ecology::flux
