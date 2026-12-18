// Open ecosystem flow accounts. Use a single conserved quantity, common
// area and period. Internal transfers run from row donor to column recipient.
#pragma once

#include <ecology/foodweb/network.hpp>
#include <optional>

namespace ecology::foodweb {

struct Network {
  Matrix internal;
  Vector input, exported, dissipated;
};

struct Audit {
  Vector incoming, outgoing, residual; // residual=incoming-outgoing
  double largest_relative = 0;
};

inline Audit audit(const Network& w) {
  using namespace detail;
  const auto n = w.internal.n;
  validate(w.internal);
  validate(w.input, n);
  validate(w.exported, n);
  validate(w.dissipated, n);
  Audit a{w.input, w.exported, Vector(n)};
  for (std::size_t i = 0; i < n; ++i) {
    a.outgoing[i] += w.dissipated[i];
    for (std::size_t j = 0; j < n; ++j) {
      a.outgoing[i] += w.internal(i, j);
      a.incoming[j] += w.internal(i, j);
    }
  }
  for (std::size_t i = 0; i < n; ++i) {
    const double scale = std::max(checked(a.incoming[i]), checked(a.outgoing[i]));
    a.residual[i] = a.incoming[i] - a.outgoing[i];
    if (scale > 0) a.largest_relative = std::max(a.largest_relative, std::abs(a.residual[i]) / scale);
  }
  return a;
}

struct Closure {
  Network network;
  Vector added_input, added_export;
};

// Explicit sensitivity scenario only. Add deficits to imports and surpluses
// to the export channel. Report every correction in the original units.
inline Closure close_boundary(const Network& w, double max_relative) {
  using namespace detail;
  const auto a = audit(w);
  require(std::isfinite(max_relative) && max_relative >= 0 && max_relative <= 1 && a.largest_relative <= max_relative,
          "foodweb: imbalance exceeds declared closure tolerance");
  const auto n = w.internal.n;
  Closure c{w, Vector(n), Vector(n)};
  for (std::size_t i = 0; i < n; ++i) {
    c.added_input[i] = std::max(0., -a.residual[i]);
    c.added_export[i] = std::max(0., a.residual[i]);
    c.network.input[i] += c.added_input[i];
    c.network.exported[i] += c.added_export[i];
  }
  return c;
}

struct Throughflow {
  Vector through, cycled, return_probability, mean_visits;
  Matrix transfer, visits;
  Matrix by_source;                 // entry input i's contribution to node j's throughflow
  Matrix to_export, to_dissipation; // fraction of input i leaving at j
  double total = 0, cycling_index = 0, average_visits = 0;
};

// Output-oriented network environ analysis in donor-row orientation.
// N=(I-P)^-1. Every external unit visits a compartment on entry. The
// visit count includes all returns, but excludes the final boundary sink.
inline Throughflow throughflow(const Network& w) {
  using namespace detail;
  const auto a = audit(w);
  require(a.largest_relative <= 1e-11, "foodweb: unbalanced flow network, inspect audit first");
  const auto n = w.internal.n;
  Throughflow t;
  t.through = a.outgoing;
  t.total = total(t.through);
  require(total(w.input) > 0, "foodweb: no external inputs");
  t.transfer = Matrix(n);
  Vector exits(n);
  for (std::size_t i = 0; i < n; ++i) {
    require(t.through[i] > 0, "foodweb: remove unused compartments");
    exits[i] = (w.exported[i] + w.dissipated[i]) / t.through[i];
    for (std::size_t j = 0; j < n; ++j)
      t.transfer(i, j) = w.internal(i, j) / t.through[i];
  }
  t.visits = visits(t.transfer, exits);
  t.by_source = Matrix(n);
  t.to_export = Matrix(n);
  t.to_dissipation = Matrix(n);
  t.cycled.resize(n);
  t.return_probability.resize(n);
  t.mean_visits.resize(n);
  for (std::size_t i = 0; i < n; ++i) {
    // Conditional on returning, visits restart with the same law. Thus
    // N_ii = 1 + Pr(return to i) N_ii, including self-transfers.
    t.return_probability[i] = std::max(0., checked(1 - 1 / t.visits(i, i)));
    t.cycled[i] = t.return_probability[i] * t.through[i];
    for (std::size_t j = 0; j < n; ++j) {
      const auto v = t.visits(i, j);
      t.by_source(i, j) = checked(w.input[i] * v);
      t.to_export(i, j) = v * (w.exported[j] / t.through[j]);
      t.to_dissipation(i, j) = v * (w.dissipated[j] / t.through[j]);
      t.mean_visits[i] += v;
    }
  }
  t.cycling_index = total(t.cycled) / t.total;
  t.average_visits = checked(t.total / total(w.input));
  return t;
}

struct Organization {
  double throughput = 0;                             // sum of the included links, each counted once
  double entropy = 0, mutual_information = 0;        // bits
  double capacity = 0, ascendency = 0, overhead = 0; // bits times flux
  std::optional<double> relative_ascendency;
};

enum class Boundary { included, internal_only };

// Ulanowicz's information indices. Include one common input source and
// separate export and dissipation sinks by default. Balance is unnecessary
// for these descriptive quantities.
inline Organization organization(const Network& w, Boundary boundary = Boundary::included) {
  using namespace detail;
  audit(w);
  require(boundary == Boundary::included || boundary == Boundary::internal_only, "foodweb: unknown boundary");
  const auto n = w.internal.n;
  const auto links = [&](const auto& visit) {
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = 0; j < n; ++j)
        if (w.internal(i, j) > 0) visit(i, j, w.internal(i, j));
      if (boundary == Boundary::included) {
        if (w.input[i] > 0) visit(n, i, w.input[i]);
        if (w.exported[i] > 0) visit(i, n, w.exported[i]);
        if (w.dissipated[i] > 0) visit(i, n + 1, w.dissipated[i]);
      }
    }
  };
  Vector row(n + 1), column(n + 2);
  links([&](auto i, auto j, double f) {
    row[i] += f;
    column[j] += f;
  });
  Organization o;
  o.throughput = total(row);
  require(o.throughput > 0, "foodweb: selected network has no flows");
  const auto log_total = std::log2(o.throughput);
  links([&](auto i, auto j, double f) {
    const auto p = f / o.throughput;
    o.entropy += p * (log_total - std::log2(f));
    o.mutual_information += p * (std::log2(f) + log_total - std::log2(row[i]) - std::log2(column[j]));
  });
  o.mutual_information = std::clamp(o.mutual_information, 0., o.entropy);
  o.capacity = checked(o.throughput * o.entropy);
  o.ascendency = checked(o.throughput * o.mutual_information);
  o.overhead = o.capacity - o.ascendency;
  if (o.entropy > 0) o.relative_ascendency = o.mutual_information / o.entropy;
  return o;
}
} // namespace ecology::foodweb
