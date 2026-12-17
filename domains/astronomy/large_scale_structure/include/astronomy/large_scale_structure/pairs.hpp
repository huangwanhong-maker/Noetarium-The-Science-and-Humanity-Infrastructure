// Weighted Landy–Szalay autocorrelation with midpoint line of sight, folded to |μ|.
// A cut in observed angle removes the same pairs from DD, DR and RR. The multipoles
// and their angular window use only the cells sampled by RR (Pinon et al. 2024).

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstddef>
#include <numbers>
#include <optional>
#include <span>
#include <stdexcept>
#include <unordered_map>
#include <vector>

#include <astronomy/large_scale_structure/redshift_space.hpp>

namespace astronomy::large_scale_structure {

struct Tracer {
  std::array<double, 3> position;  // comoving Cartesian Mpc from the observer
  double weight = 1;
};

// Feldman, Kaiser & Peacock (1994). Number density in Mpc⁻³, reference power in Mpc³.
inline double fkp_weight(double density, double power) {
  if (!(density >= 0 && power >= 0 && std::isfinite(density * power)))
    throw std::invalid_argument("FKP requires nonnegative density and power with finite product");
  return 1 / (1 + density * power);
}

inline Tracer from_sky(const cosmology::Distances& distances, double ra, double dec, double z, double weight = 1) {
  if (!(std::isfinite(ra) && std::abs(dec) <= std::numbers::pi / 2 && z > 0 && std::isfinite(z)
        && weight >= 0 && std::isfinite(weight)))
    throw std::invalid_argument("from_sky expects angles in radians, positive redshift and nonnegative weight");
  if (distances.space().omega_curvature() != 0)
    throw std::invalid_argument("Cartesian pair separations require a flat fiducial cosmology");
  const double r = distances.comoving(z), xy = r * std::cos(dec);
  return {{xy * std::cos(ra), xy * std::sin(ra), r * std::sin(dec)}, weight};
}

struct PairCell {
  double dd = 0, dr = 0, rr = 0;   // fractions of each catalogue pair total, before any pair selection
  double rr_separation = 0;        // sums with the same normalisation as rr
  Multipoles rr_legendre{};

  std::optional<double> correlation() const {
    if (rr == 0) return std::nullopt;
    return (dd - 2 * dr + rr) / rr;
  }
};

struct Projection {
  double coverage = 0;             // fraction of [0,1] in cells with RR > 0
  double separation = 0;           // mean of RR-weighted distances over supported cells
  Multipoles measured{};
  std::array<Multipoles, 3> window{};  // rows observed, columns true

  Multipoles predict(const Multipoles& theory) const {
    Multipoles p{};
    for (std::size_t i = 0; i < 3; ++i)
      for (std::size_t j = 0; j < 3; ++j) p[i] += window[i][j] * theory[j];
    return p;
  }
};

struct PairShell {
  double lower, upper;  // [lower, upper) Mpc
  std::vector<PairCell> cells;  // equal widths on |μ| in [0,1], including μ = 1

  // Each observed cell has a constant estimate. Integrate L_ℓ exactly across its
  // width. The theory at fixed s is averaged within that cell at the actual RR
  // directions, including any anisotropy left by the angular cut.
  std::optional<Projection> project() const {
    const auto primitive = [](double mu) -> Multipoles {
      const double x = mu * mu;
      return {mu, mu * (x - 1) / 2, mu * (7 * x * x - 10 * x + 3) / 8};
    };
    Projection out;
    const double n = static_cast<double>(cells.size());
    std::size_t covered = 0;
    for (std::size_t i = 0; i < cells.size(); ++i) {
      const auto& c = cells[i];
      const auto xi = c.correlation();
      if (!xi) continue;
      ++covered;
      out.separation += c.rr_separation / c.rr;
      const auto low = primitive(i / n), high = primitive((i + 1) / n);
      for (std::size_t m = 0; m < 3; ++m) {
        const double w = (4 * m + 1) * (high[m] - low[m]);
        out.measured[m] += w * *xi;
        for (std::size_t j = 0; j < 3; ++j) out.window[m][j] += w * (c.rr_legendre[j] / c.rr);
      }
    }
    if (!covered) return std::nullopt;
    out.coverage = covered / n;
    out.separation /= covered;
    for (std::size_t m = 0; m < 3; ++m) {
      out.measured[m] /= out.coverage;
      for (double& x : out.window[m]) x /= out.coverage;
    }
    return out;
  }
};

enum class PairSearch { direct, cells };

// In cells mode a sparse grid of width s_max leaves only 27 neighbouring cells
// to inspect. candidates counts actual distance evaluations in all three sums.
// Direct enumeration remains the reference for small catalogues. Cross pairs
// are counted once over D × R, auto pairs once per unordered pair. Normalisations include
// all such weights, even for pairs beyond the chosen separation or angular cuts.
inline std::vector<PairShell> landy_szalay(std::span<const Tracer> data, std::span<const Tracer> randoms,
                                          std::span<const double> edges, std::size_t mu_bins, double min_angle = 0,
                                          PairSearch search = PairSearch::direct, std::uint64_t* candidates = nullptr) {
  if (candidates) *candidates = 0;
  if (!(edges.size() >= 2 && edges.front() >= 0 && mu_bins > 0 && min_angle >= 0 && min_angle <= std::numbers::pi))
    throw std::invalid_argument("invalid separation bins, angular bins or angular threshold");
  std::vector<PairShell> shells;
  for (std::size_t i = 1; i < edges.size(); ++i) {
    if (!(std::isfinite(edges[i]) && edges[i - 1] < edges[i])) throw std::invalid_argument("separation edges must increase");
    shells.push_back({edges[i - 1], edges[i], std::vector<PairCell>(mu_bins)});
  }

  // Scale weights before forming products and sum auto weights by prefix sums,
  // avoiding the cancellation in ((Σ w)² − Σ w²)/2 for a dominant tracer.
  struct Source { std::array<double, 3> position, direction; double weight; };
  using Cell = std::array<std::int64_t, 3>;
  struct Hash {
    std::size_t operator()(const Cell& cell) const {
      std::size_t hash = 0;
      for (auto value : cell) hash = (hash ^ static_cast<std::size_t>(value)) * 1099511628211ULL;
      return hash;
    }
  };
  struct Catalogue {
    std::vector<Source> sources;
    std::unordered_map<Cell, std::vector<std::size_t>, Hash> cells;
    double total = 0, pairs = 0;
  };
  const auto prepare = [&](std::span<const Tracer> input) {
    Catalogue points;
    points.sources.reserve(input.size());
    double largest = 0;
    for (const auto& p : input) {
      if (!(p.weight >= 0 && std::isfinite(p.weight))) throw std::invalid_argument("invalid tracer weight");
      largest = std::max(largest, p.weight);
    }
    for (const auto& p : input) {
      if (p.weight == 0) continue;
      const auto [x, y, z] = p.position;
      const double r = std::hypot(x, y, z), w = p.weight / largest;
      if (!(r > 0 && std::isfinite(r))) throw std::invalid_argument("a tracer must have finite positive distance");
      if (search == PairSearch::cells) {
        Cell key;
        for (std::size_t axis = 0; axis < 3; ++axis) {
          const double index = std::floor(p.position[axis] / edges.back());
          if (!(std::abs(index) < 0x1p52)) throw std::invalid_argument("pair grid exceeds coordinate resolution");
          key[axis] = static_cast<std::int64_t>(index);
        }
        points.cells[key].push_back(points.sources.size());
      }
      points.sources.push_back({p.position, {x / r, y / r, z / r}, w});
      points.pairs += points.total * w;
      points.total += w;
    }
    if (!(points.pairs > 0)) throw std::invalid_argument("each catalogue needs two positively weighted tracers");
    return points;
  };
  const auto d = prepare(data), r = prepare(randoms);
  const double chord = 2 * std::sin(min_angle / 2);

  enum class Kind { dd, dr, rr };
  const auto count = [&](const Catalogue& a, const Catalogue& b, Kind kind) {
    const double normalization = kind == Kind::dr ? a.total * b.total : a.pairs;
    const auto accumulate = [&](std::size_t i, std::size_t j) {
      if (candidates) ++*candidates;
      const auto& p = a.sources[i];
      const auto& q = b.sources[j];
      const auto& x = p.position;
      const auto& y = q.position;
      const double dx = x[0] - y[0], dy = x[1] - y[1], dz = x[2] - y[2];
      const double s = std::hypot(dx, dy, dz);
      if (s == 0 || s < edges.front() || s >= edges.back()) return;
      if (min_angle > 0) {
        const auto& u = p.direction;
        const auto& v = q.direction;
        if (std::hypot(u[0] - v[0], u[1] - v[1], u[2] - v[2]) < chord) return;
      }
      const double lx = x[0] + y[0], ly = x[1] + y[1], lz = x[2] + y[2];
      const double length = std::hypot(lx, ly, lz);
      if (!(length > 0 && std::isfinite(length))) throw std::domain_error("undefined midpoint line of sight");
      const double mu = std::abs(dx / s * (lx / length) + dy / s * (ly / length) + dz / s * (lz / length));
      const double folded = std::min(1.0, mu);
      const auto bin = std::min(mu_bins - 1, static_cast<std::size_t>(folded * mu_bins));
      auto& c = shells[std::upper_bound(edges.begin(), edges.end(), s) - edges.begin() - 1].cells[bin];
      const double weight = p.weight * q.weight / normalization;
      if (kind == Kind::dd) c.dd += weight;
      if (kind == Kind::dr) c.dr += weight;
      if (kind == Kind::rr) {
        c.rr += weight;
        c.rr_separation += weight * s;
        const auto l = legendre_even(folded);
        for (std::size_t k = 0; k < 3; ++k) c.rr_legendre[k] += weight * l[k];
      }
    };
    if (search == PairSearch::direct) {
      for (std::size_t i = 0; i < a.sources.size(); ++i)
        for (std::size_t j = kind == Kind::dr ? 0 : i + 1; j < b.sources.size(); ++j) accumulate(i, j);
      return;
    }
    for (const auto& [key, here] : a.cells) {
      for (int offset = kind == Kind::dr ? 0 : 13; offset < 27; ++offset) {
        const Cell target{key[0] + offset / 9 - 1, key[1] + offset / 3 % 3 - 1, key[2] + offset % 3 - 1};
        const auto found = b.cells.find(target);
        if (found == b.cells.end()) continue;
        const auto& there = found->second;
        for (std::size_t i = 0; i < here.size(); ++i) {
          const std::size_t start = kind != Kind::dr && offset == 13 ? i + 1 : 0;
          for (std::size_t j = start; j < there.size(); ++j) accumulate(here[i], there[j]);
        }
      }
    }
  };
  count(d, d, Kind::dd);
  count(d, r, Kind::dr);
  count(r, r, Kind::rr);
  return shells;
}

}  // namespace astronomy::large_scale_structure
