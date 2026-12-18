// Distance-independent cohort dynamics, with explicit operation timing.
// Units are years, cm DBH, stems/ha, m²/ha basal area and kg C/ha.
#pragma once
#include "deadwood.hpp"
#include <ecology/forest/allometry.hpp>
#include <calx/quadrature/gauss_kronrod.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <vector>

namespace ecology::forest::dynamics {

struct Traits {
  double increment = 0;            // maximum cm/year in the absence of competition
  std::optional<double> asymptote; // absent means unbounded linear potential
  double death = 0;                // baseline instantaneous natural hazard, per year
  double growth_ba = 0, growth_larger = 0, growth_stress = 0;
  double death_ba = 0, death_larger = 0, death_stress = 0;
  double standing = 1; // share of naturally killed aboveground biomass entering snags
  double fire_susceptibility = 1;
};

struct Cohort {
  Taxon taxon;
  double stems, dbh;
  Traits traits;
  double basal_area() const { return stems * std::numbers::pi * (dbh / 200) * (dbh / 200); }
};
struct Stand {
  std::vector<Cohort> live;
  Pools pools;
  double legacy = 0; // drought memory in [0,1]
};
struct Model {
  Scheme allometry;
  Decay decay;
  double memory_years = 0; // 0 implies instantaneous equilibration to current stress
};

enum class Order { smallest_first, largest_first, proportional };
struct Thinning {
  double residual_ba; // m²/ha target, no cut below this
  Order order = Order::smallest_first;
  double durable = 0, short_lived = 0, fuel = 0; // shares of cut aboveground carbon, residual becomes downwood
};
struct Fire {
  double severity = 0; // kill fraction for unit susceptibility
  double consume_killed = 0, consume_snag = 0, consume_down = 0;
};
struct Period {
  double years, drought = 0, warming_c = 0;
  std::optional<Thinning> thin;
  Fire fire;
  std::vector<Cohort> ingrowth; // at period end, after thinning and fire
};

struct Stock {
  double stems = 0, basal_area = 0, aboveground = 0, roots = 0;
  Pools pools;
  double outside_range = 0, fallback = 0; // stems/ha, can overlap
  double live() const { return aboveground + roots; }
  double onsite() const { return live() + pools.detritus(); }
  double total() const { return onsite() + pools.products(); }
};
struct Fluxes {
  double increment = 0, ingrowth = 0;
  double respiration = 0, product_oxidation = 0, fuel = 0, wildfire = 0;
  double deaths = 0, cut = 0, fire_killed = 0;                    // stems/ha
  double mortality_carbon = 0, cut_carbon = 0, killed_carbon = 0; // whole trees including roots
  double manufactured = 0, fallen = 0;                            // gross inflows to products, snags falling to downwood
  double released() const { return respiration + product_oxidation + fuel + wildfire; }
};
struct Transition {
  Stand end;
  Stock opening, closing;
  Fluxes flux;
  double mean_stress = 0;
  double residual() const { return opening.total() + flux.increment + flux.ingrowth - closing.total() - flux.released(); }
};

namespace detail {
struct Mass {
  double aboveground, roots;
  double total() const { return aboveground + roots; }
};
inline Mass mass(const Scheme& scheme, const Taxon& taxon, double diameter) {
  const auto e = estimate(scheme, taxon, diameter);
  const double a = scheme.carbon_fraction * e.aboveground;
  const double b = scheme.carbon_fraction * e.roots;
  positive(a);
  nonnegative(b);
  return {a, b};
}
inline const Group& check_group(const Scheme& scheme, const Cohort& c) {
  positive(c.stems);
  positive(c.dbh);
  positive(c.basal_area());
  const auto a = assign(scheme, c.taxon);
  if (a.group >= scheme.groups.size()) throw std::invalid_argument("group index outside scheme");
  const auto& g = scheme.groups[a.group];
  nonnegative(g.d_min);
  if (!(g.d_max >= g.d_min && g.d_max > 0 && g.aboveground))
    throw std::invalid_argument("missing biomass or invalid diameter range");
  positive(g.aboveground->scale);
  positive(g.aboveground->b1);
  if (!std::isfinite(g.aboveground->b0) || (g.roots && (!std::isfinite(g.roots->b0) || !std::isfinite(g.roots->b1))))
    throw std::invalid_argument("nonfinite biomass coefficients");
  // Require nondecreasing aboveground and root stocks throughout the projected diameter path.
  if (g.roots && g.roots->b1 > c.dbh * g.aboveground->b1)
    throw std::invalid_argument("decreasing root biomass at initial diameter");
  const auto& v = c.traits;
  for (double x : {v.increment, v.death, v.growth_ba, v.growth_larger, v.growth_stress, v.death_ba, v.death_larger,
                   v.death_stress, v.fire_susceptibility})
    nonnegative(x);
  if (v.asymptote) positive(*v.asymptote);
  fraction(v.standing);
  return g;
}
inline void check_thinning(const Thinning& t) {
  nonnegative(t.residual_ba);
  fraction(t.durable);
  fraction(t.short_lived);
  fraction(t.fuel);
  fraction(t.durable + t.short_lived + t.fuel);
  if (t.order != Order::smallest_first && t.order != Order::largest_first && t.order != Order::proportional)
    throw std::invalid_argument("unknown cutting order");
}
inline std::vector<std::size_t> diameter_order(const std::vector<Cohort>& live) {
  std::vector<std::size_t> index(live.size());
  std::iota(index.begin(), index.end(), 0);
  std::sort(index.begin(), index.end(), [&](auto i, auto j) { return live[i].dbh > live[j].dbh; });
  return index;
}
} // namespace detail

inline Stock stock(const Model& model, const Stand& stand) {
  Stock s;
  detail::fraction(stand.legacy);
  detail::check_pools(stand.pools);
  s.pools = stand.pools;
  const auto& scheme = model.allometry;
  detail::fraction(scheme.carbon_fraction);
  detail::positive(scheme.carbon_fraction);
  detail::positive(scheme.open_grown);
  for (const auto& c : stand.live) {
    const auto& g = detail::check_group(scheme, c);
    auto m = detail::mass(scheme, c.taxon, c.dbh);
    s.aboveground += m.aboveground * c.stems;
    s.roots += m.roots * c.stems;
    s.basal_area += c.basal_area();
    s.stems += c.stems;
    if (c.dbh < g.d_min || c.dbh > g.d_max) s.outside_range += c.stems;
    if (assign(scheme, c.taxon).match == Match::fallback) s.fallback += c.stems;
  }
  detail::finite(s.total());
  detail::finite(s.stems);
  detail::finite(s.basal_area);
  return s;
}

// Size ties are a single block. Cutting to the boundary of a block removes
// the same fraction of each of its cohorts, irrespective of input order.
inline std::vector<double> cutting_fractions(const std::vector<Cohort>& live, const Thinning& t) {
  detail::check_thinning(t);
  double area = 0;
  for (const auto& c : live) {
    detail::positive(c.stems);
    detail::positive(c.dbh);
    detail::positive(c.basal_area());
    area += c.basal_area();
  }
  std::vector<double> cut(live.size());
  if (detail::finite(area) <= t.residual_ba) return cut;
  if (t.residual_ba == 0) return std::vector<double>(live.size(), 1.);
  double remaining = area - t.residual_ba;
  if (t.order == Order::proportional) return std::vector<double>(live.size(), remaining / area);
  auto order = detail::diameter_order(live);
  if (t.order == Order::smallest_first) std::reverse(order.begin(), order.end());
  for (std::size_t i = 0; i < order.size() && remaining > 0;) {
    std::size_t j = i;
    double block = 0;
    while (j < order.size() && live[order[i]].dbh == live[order[j]].dbh)
      block += live[order[j++]].basal_area();
    const double fraction = std::min(1., remaining / block);
    while (i < j)
      cut[order[i++]] = fraction;
    remaining -= block;
  }
  return cut;
}

namespace detail {
// Exact diameter path while opening competition and interval-average
// stress are frozen. Integrate the continuous flow of deaths at the size
// attained at death, propagating each input for the remaining time.
inline void grow(Cohort& c, const Model& model, const Decay& k, const Period& period, double larger, Transition& out) {
  const auto& v = c.traits;
  const double area = out.opening.basal_area, stress = out.mean_stress;
  const double speed = v.increment * std::exp(-v.growth_ba * area - v.growth_larger * larger - v.growth_stress * stress);
  const double h = finite(v.death + v.death_ba * area + v.death_larger * larger + v.death_stress * stress);
  const double years = period.years;
  const double hazard = h * years;
  // Do not let an unresolved narrow pulse at a quadrature endpoint look like zero mortality.
  if (hazard > 100 || (v.asymptote && *v.asymptote > c.dbh && speed * years / *v.asymptote > 100))
    throw std::invalid_argument("subdivide a stand period spanning over 100 demographic time constants");
  const auto diameter = [&](double t) {
    if (!v.asymptote) return finite(c.dbh + speed * t);
    return c.dbh + std::max(0., *v.asymptote - c.dbh) * -std::expm1(-speed * t / *v.asymptote);
  };
  auto at = [&](double t) { return mass(model.allometry, c.taxon, diameter(t)); };
  const auto initial = at(0), final = at(years);
  const double dead = c.stems * -std::expm1(-hazard);
  const double alive = c.stems * std::exp(-hazard);
  auto& f = out.flux;
  f.deaths += dead;
  f.increment += alive * (final.total() - initial.total());
  if (dead > 0) {
    // Integrals are per entering stem. At a hard cap split the integrand
    // at its derivative discontinuity, even when close to an endpoint.
    double split = years;
    if (model.allometry.cap_beyond_range) {
      const auto cap = model.allometry.groups[assign(model.allometry, c.taxon).group].d_max;
      if (cap > c.dbh && cap < diameter(years)) {
        split = v.asymptote ? -*v.asymptote * std::log1p(-(cap - c.dbh) / (*v.asymptote - c.dbh)) / speed
                            : (cap - c.dbh) / speed;
        split = std::clamp(split, 0., years);
      }
    }
    auto integrate = [&](auto value) {
      auto integral = [&](double a, double b) {
        auto weighted = [&](double t) { return h * std::exp(-h * t) * value(t, at(t)); };
        const auto r = calx::quadrature::integrate(weighted, a, b, 1e-13, 2e-11);
        if (!r.converged) throw std::runtime_error("continuous forest mortality integral failed to converge");
        return finite(r.value);
      };
      return finite(c.stems * (integral(0, split) + (split < years ? integral(split, years) : 0.)));
    };
    const auto extra = integrate([&](double, Mass m) { return m.total() - initial.total(); });
    f.increment += extra;
    f.mortality_carbon += initial.total() * dead + extra;
    auto deposit = [&](double t, Mass m) {
      return impulse({v.standing * m.aboveground, (1 - v.standing) * m.aboveground, m.roots}, k, years - t);
    };
    auto& p = out.end.pools;
    p.snag += integrate([&](double t, Mass m) { return deposit(t, m).remaining.snag; });
    p.down += integrate([&](double t, Mass m) { return deposit(t, m).remaining.down; });
    p.roots += integrate([&](double t, Mass m) { return deposit(t, m).remaining.roots; });
    f.respiration += integrate([&](double t, Mass m) { return deposit(t, m).respiration; });
    f.fallen += integrate([&](double t, Mass m) { return deposit(t, m).fallen; });
  }
  c.dbh = diameter(years);
  c.stems = alive;
}

inline void harvest(Stand& s, const Scheme& scheme, const Thinning& thin, Fluxes& f) {
  const auto fractions = cutting_fractions(s.live, thin);
  for (std::size_t j = 0; j < s.live.size(); ++j) {
    auto& c = s.live[j];
    const double n = c.stems * fractions[j];
    const auto m = mass(scheme, c.taxon, c.dbh);
    const double wood = n * m.aboveground;
    c.stems *= 1 - fractions[j];
    f.cut += n;
    f.cut_carbon += n * m.total();
    f.fuel += wood * thin.fuel;
    f.manufactured += wood * (thin.durable + thin.short_lived);
    s.pools.durable += wood * thin.durable;
    s.pools.short_lived += wood * thin.short_lived;
    s.pools.down += wood * (1 - (thin.durable + thin.short_lived + thin.fuel));
    s.pools.roots += n * m.roots;
  }
}

inline void burn(Stand& s, const Scheme& scheme, const Fire& fire, Fluxes& f) {
  for (double x : {fire.severity, fire.consume_killed, fire.consume_snag, fire.consume_down})
    fraction(x);
  auto& p = s.pools;
  f.wildfire += fire.consume_snag * p.snag + fire.consume_down * p.down;
  p.snag *= 1 - fire.consume_snag;
  p.down *= 1 - fire.consume_down;
  for (auto& c : s.live) {
    const double susceptibility = c.traits.fire_susceptibility;
    if (susceptibility == 0 || fire.severity == 0) continue;
    const double log_survival =
        fire.severity == 1 ? -std::numeric_limits<double>::infinity() : susceptibility * std::log1p(-fire.severity);
    const double n = c.stems * -std::expm1(log_survival);
    c.stems *= std::exp(log_survival);
    const auto m = mass(scheme, c.taxon, c.dbh);
    f.fire_killed += n;
    f.killed_carbon += n * m.total();
    f.wildfire += n * m.aboveground * fire.consume_killed;
    p.snag += n * m.aboveground * (1 - fire.consume_killed);
    p.roots += n * m.roots;
  }
}
} // namespace detail

inline Transition advance(const Model& model, const Stand& stand, const Period& period) {
  detail::positive(period.years);
  detail::fraction(period.drought);
  detail::nonnegative(model.memory_years);
  Transition out;
  out.opening = stock(model, stand);
  const auto k = detail::warmed(model.decay, period.warming_c);
  if (std::max({k.snag + k.fall, k.down, k.roots}) * period.years > 100)
    throw std::invalid_argument("subdivide a stand period spanning over 100 decomposition time constants");
  const auto d = detail::impulse(stand.pools, k, period.years);
  out.end = {stand.live, d.remaining, period.drought};
  out.flux.respiration = d.respiration;
  out.flux.product_oxidation = d.oxidation;
  out.flux.fallen = d.fallen;
  out.mean_stress = period.drought;
  if (model.memory_years > 0) {
    const double x = period.years / model.memory_years;
    const double retain = std::exp(-x), mean = x == 0 ? 1 : -std::expm1(-x) / x;
    out.end.legacy = std::lerp(period.drought, stand.legacy, retain);
    out.mean_stress = std::lerp(period.drought, stand.legacy, mean);
  }
  const auto order = detail::diameter_order(stand.live);
  double larger = 0, area = 0;
  for (std::size_t j = 0; j < order.size(); ++j) {
    const auto i = order[j];
    if (!j || stand.live[i].dbh != stand.live[order[j - 1]].dbh) larger = area;
    area += stand.live[i].basal_area();
    detail::grow(out.end.live[i], model, k, period, larger, out);
  }
  if (period.thin) detail::harvest(out.end, model.allometry, *period.thin, out.flux);
  detail::burn(out.end, model.allometry, period.fire, out.flux);
  std::erase_if(out.end.live, [](const Cohort& c) { return c.stems == 0; });
  out.flux.ingrowth = stock(model, Stand{period.ingrowth, {}, 0}).live();
  out.end.live.insert(out.end.live.end(), period.ingrowth.begin(), period.ingrowth.end());
  out.closing = stock(model, out.end);
  detail::finite(out.flux.released());
  detail::finite(out.residual());
  return out;
}
} // namespace ecology::forest::dynamics
