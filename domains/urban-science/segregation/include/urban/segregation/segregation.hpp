// Group sorting at home, at work and on the links. See segregation/README.md
// for the sampling units, derivations and the conditional independence benchmark.
#pragma once
#include <calx/linalg/rectangular.hpp>
#include <nomos/measurement/specialisation.hpp>
#include <physis/statistical_mechanics/mixing.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace urban::segregation {
using Table = calx::linalg::Rectangular;
using Index = std::size_t;
using Values = std::vector<double>;
using Ids = std::vector<Index>;

namespace detail {
inline void require(bool valid, const char* what) {
  if (!valid) throw std::invalid_argument(what);
}
inline Index product(Index a, Index b) {
  if (!a || !b) throw std::invalid_argument("segregation: empty dimension");
  if (a > Values{}.max_size() / b) throw std::length_error("segregation: table too large");
  return a * b;
}
inline void shape(const Table& x) { require(x.a.size() == product(x.rows, x.cols), "segregation: malformed table"); }
inline Table table(Index r, Index c) {
  product(r, c);
  return Table(r, c);
}
inline double finite(long double value) {
  if (!std::isfinite(value) || std::abs(value) > std::numeric_limits<double>::max())
    throw std::overflow_error("segregation: result outside double range");
  return static_cast<double>(value);
}
inline void whole(double x) {
  require(std::isfinite(x) && x >= 0 && x == std::floor(x) && x <= 0x1p52,
          "segregation: expected nonnegative integer counts up to 2^52");
}
struct Mass {
  Values row, column;
  double total = 0;
};
inline Mass margins(const Table& x, bool integer = false) {
  shape(x);
  Mass m{Values(x.rows), Values(x.cols)};
  for (Index i = 0; i < x.rows; ++i)
    for (Index g = 0; g < x.cols; ++g) {
      double a = x(i, g);
      require(a >= 0 && std::isfinite(a), "segregation: nonnegative finite counts required");
      if (integer) {
        whole(a);
        require(a <= 0x1p52 - m.total, "segregation: total count exceeds 2^52");
      }
      m.total += a;
      m.row[i] += a;
      m.column[g] += a;
    }
  require(m.total > 0 && std::isfinite(m.total), "segregation: finite positive total required");
  for (double v : m.column)
    require(v > 0, "segregation: group absent from study population");
  return m;
}
inline physis::statistical_mechanics::Mixing information(const Table& x, const Mass& m) {
  // Check products before the generic information calculation. Underflow or
  // overflow in the likelihood ratios would invalidate even a finite result.
  for (Index i = 0; i < x.rows; ++i)
    for (Index g = 0; g < x.cols; ++g)
      if (x(i, g) > 0) {
        double a = x(i, g) * m.total, b = m.row[i] * m.column[g];
        if (!std::isnormal(a) || !std::isnormal(b) || !std::isnormal(a / b))
          throw std::overflow_error("segregation: rescale counts for information ratios");
      }
  return physis::statistical_mechanics::mixing(x);
}
} // namespace detail

struct Profile {
  double total = 0;
  Values size, group;
  physis::statistical_mechanics::Mixing information; // mutual information, normalized H and local terms
  Table dissimilarity, exposure;                     // group by group, exposure includes the focal unit
  double same_group = 0;                             // population average diagonal exposure
};

inline Profile profile(const Table& population) {
  auto m = detail::margins(population);
  const auto groups = population.cols;
  Profile out{m.total,
              m.row,
              m.column,
              detail::information(population, m),
              detail::table(groups, groups),
              detail::table(groups, groups)};
  Values a(population.rows), b(population.rows);
  for (Index g = 0; g < groups; ++g) {
    for (Index i = 0; i < population.rows; ++i)
      a[i] = population(i, g);
    for (Index h = 0; h < groups; ++h) {
      long double exposure = 0;
      for (Index i = 0; i < population.rows; ++i)
        if (m.row[i] > 0) exposure += (static_cast<long double>(a[i]) / m.column[g]) * (population(i, h) / m.row[i]);
      out.exposure(g, h) = static_cast<double>(exposure);
      if (g < h) {
        for (Index i = 0; i < population.rows; ++i)
          b[i] = population(i, h);
        out.dissimilarity(g, h) = out.dissimilarity(h, g) = nomos::measurement::dissimilarity(a, b);
      }
    }
    out.same_group += (m.column[g] / m.total) * out.exposure(g, g);
  }
  return out;
}

struct Peers {
  Table exposure; // probability of a distinct second unit in the specified group
  Values alone;   // probability of no other unit at this place
};
inline Peers peers(const Table& counts) {
  auto m = detail::margins(counts, true);
  Peers out{detail::table(counts.cols, counts.cols), Values(counts.cols)};
  for (Index i = 0; i < counts.rows; ++i)
    for (Index g = 0; g < counts.cols; ++g)
      if (counts(i, g) > 0) {
        const auto share = counts(i, g) / m.column[g];
        if (m.row[i] == 1)
          out.alone[g] += share;
        else
          for (Index h = 0; h < counts.cols; ++h)
            out.exposure(g, h) += share * ((counts(i, h) - (g == h ? 1. : 0.)) / (m.row[i] - 1));
      }
  return out;
}

struct Flows {
  Index homes = 0, works = 0;
  Table cells; // row home*works+work, column group
  double& operator()(Index o, Index d, Index g) { return cells(o * works + d, g); }
  double operator()(Index o, Index d, Index g) const { return cells(o * works + d, g); }
};

inline Flows zeros(Index homes, Index works, Index groups) {
  return {homes, works, detail::table(detail::product(homes, works), groups)};
}

struct Margins {
  Table home, work, od;
  Values residents, jobs, groups;
  double total = 0;
};
inline Margins margins(const Flows& f, bool integer = false) {
  detail::require(f.cells.rows == detail::product(f.homes, f.works),
                  "segregation: one row for each home and workplace pair");
  auto m = detail::margins(f.cells, integer);
  Margins out{detail::table(f.homes, f.cells.cols),
              detail::table(f.works, f.cells.cols),
              detail::table(f.homes, f.works),
              Values(f.homes),
              Values(f.works),
              m.column,
              m.total};
  for (Index o = 0; o < f.homes; ++o)
    for (Index d = 0; d < f.works; ++d) {
      auto n = m.row[o * f.works + d];
      out.od(o, d) = n;
      out.residents[o] += n;
      out.jobs[d] += n;
      for (Index g = 0; g < f.cells.cols; ++g) {
        out.home(o, g) += f(o, d, g);
        out.work(d, g) += f(o, d, g);
      }
    }
  return out;
}

namespace detail {
inline Table neutral(const Margins& m) {
  auto work = table(m.work.rows, m.work.cols);
  for (Index o = 0; o < m.home.rows; ++o)
    if (m.residents[o] > 0)
      for (Index d = 0; d < m.work.rows; ++d)
        if (m.od(o, d) > 0)
          for (Index g = 0; g < m.groups.size(); ++g)
            work(d, g) += m.od(o, d) * (m.home(o, g) / m.residents[o]);
  return work;
}
} // namespace detail

struct Sorting {
  Profile home, work;
  Table reference_counts; // destination counts under G independent of D given O
  Profile reference;
  double joint = 0; // I(G ; O,D)
  double work_given_home = 0, home_given_work = 0;
  Values by_home, by_work;                        // population-weighted conditional information contributions
  double pooling = 0, destination_difference = 0; // work minus home = pooling + destination_difference
};

inline Sorting sorting(const Flows& f) {
  auto m = margins(f);
  Sorting s;
  s.home = profile(m.home);
  s.work = profile(m.work);
  s.reference_counts = detail::neutral(m);
  s.reference = profile(s.reference_counts);
  s.pooling = s.reference.information.departure - s.home.information.departure;
  s.destination_difference = s.work.information.departure - s.reference.information.departure;
  s.joint = detail::information(f.cells, detail::margins(f.cells)).departure;
  s.by_home.resize(f.homes);
  s.by_work.resize(f.works);
  for (Index o = 0; o < f.homes; ++o)
    for (Index d = 0; d < f.works; ++d)
      if (m.od(o, d) > 0)
        for (Index g = 0; g < f.cells.cols; ++g)
          if (f(o, d, g) > 0) {
            const long double n = f(o, d, g);
            s.by_home[o] += static_cast<double>(
                (n / m.total) * std::log((n * m.residents[o]) / (static_cast<long double>(m.od(o, d)) * m.home(o, g))));
            s.by_work[d] += static_cast<double>(
                (n / m.total) * std::log((n * m.jobs[d]) / (static_cast<long double>(m.od(o, d)) * m.work(d, g))));
          }
  for (double& v : s.by_home)
    s.work_given_home += v = std::max(0., v);
  for (double& v : s.by_work)
    s.home_given_work += v = std::max(0., v);
  return s;
}

namespace detail {
using Kernel = std::vector<std::vector<std::pair<Index, double>>>;
inline Kernel kernel(const Table& x, Index rows) {
  shape(x);
  require(x.rows == rows, "segregation: crosswalk source labels disagree");
  Kernel out(rows);
  for (Index i = 0; i < rows; ++i) {
    long double sum = 0;
    for (Index j = 0; j < x.cols; ++j) {
      double w = x(i, j);
      require(std::isfinite(w) && w >= 0, "segregation: invalid crosswalk share");
      if (w > 0) out[i].emplace_back(j, w);
      sum += w;
    }
    require(std::abs(sum - 1) <= 1.e-12L, "segregation: crosswalk must map all mass");
    for (auto& entry : out[i])
      entry.second = static_cast<double>(entry.second / sum);
  }
  return out;
}
} // namespace detail

// Group-blind kernels independently relocate the two endpoints. A
// deterministic aggregation is the special case of a point mass in each row.
inline Flows rezone(const Flows& f, const Table& home_map, const Table& work_map) {
  margins(f);
  auto home = detail::kernel(home_map, f.homes), work = detail::kernel(work_map, f.works);
  auto out = zeros(home_map.cols, work_map.cols, f.cells.cols);
  for (Index o = 0; o < f.homes; ++o)
    for (Index d = 0; d < f.works; ++d)
      for (Index g = 0; g < f.cells.cols; ++g)
        if (f(o, d, g) > 0)
          for (auto [i, p] : home[o])
            for (auto [j, q] : work[d]) {
              double x = f(o, d, g) * p * q;
              if (!x) throw std::overflow_error("segregation: positive transfer underflow");
              out(i, j, g) += x;
            }
  margins(out);
  return out;
}

inline Table partition(std::span<const Index> zones, Index count) {
  auto out = detail::table(zones.size(), count);
  for (Index i = 0; i < zones.size(); ++i) {
    detail::require(zones[i] < count, "segregation: label outside target partition");
    out(i, zones[i]) = 1;
  }
  return out;
}
} // namespace urban::segregation
