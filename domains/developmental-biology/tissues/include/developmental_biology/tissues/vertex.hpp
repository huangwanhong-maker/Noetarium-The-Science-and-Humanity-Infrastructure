// Oriented polygonal cell sheets. Area and perimeter elasticities belong
// to cells. A line tension belongs to a single undirected edge.
#pragma once
#include <physis/computational_geometry/planar.hpp>
#include <cmath>
#include <map>
#include <set>
#include <numeric>
#include <algorithm>
#include <stdexcept>
#include <vector>

namespace developmental_biology::tissues {
using physis::computational_geometry::Point2;
using Points = std::vector<Point2>;
using Ring = std::vector<std::size_t>;
using Edge = std::pair<std::size_t, std::size_t>;

struct Cell {
  Ring vertices;
  double area_target, perimeter_target;
  double area_modulus = 1, perimeter_modulus = 1;
};

struct Sheet {
  Points positions;
  std::vector<Cell> cells;
  double interior_tension = 0, boundary_tension = 0;
};

struct Mechanics {
  double area_energy = 0, perimeter_energy = 0, edge_energy = 0;
  std::vector<double> area, perimeter, pressure, contractility;
  Points forces, hessian_vector;
  std::size_t boundary_edges = 0, interior_edges = 0;
  double energy() const { return area_energy + perimeter_energy + edge_energy; }
};

namespace detail {
inline Point2 delta(Point2 a, Point2 b) { return {a[0] - b[0], a[1] - b[1]}; }
inline Point2 times(double s, Point2 a) { return {s * a[0], s * a[1]}; }
inline void axpy(Point2& a, double s, Point2 b) {
  for (int j = 0; j < 2; ++j)
    a[j] += s * b[j];
}
inline double dot(Point2 a, Point2 b) { return a[0] * b[0] + a[1] * b[1]; }
inline Point2 cw(Point2 a) { return {a[1], -a[0]}; }
inline double length(Point2 a) { return std::hypot(a[0], a[1]); }
inline bool finite(Point2 a) { return std::isfinite(a[0]) && std::isfinite(a[1]); }
inline auto edge(std::size_t a, std::size_t b) -> Edge { return std::minmax(a, b); }

struct Incidence {
  std::map<Edge, std::size_t> owner; // oriented boundary -> cell on the left
  std::set<Edge> edges;
  std::vector<Ring> stars;
  std::vector<bool> boundary;
};

inline Incidence validate(const Sheet& s) {
  const auto& x = s.positions;
  if (s.cells.empty() || !std::isfinite(s.boundary_tension) || !std::isfinite(s.interior_tension))
    throw std::invalid_argument("need cells and finite tensions");
  Incidence t;
  t.stars.resize(x.size());
  t.boundary.resize(x.size());
  // Each corner contributes the sector from its outgoing to its incoming ray.
  std::vector<std::map<std::size_t, std::size_t>> links(x.size());
  std::set<Point2> distinct;
  for (auto p : x)
    if (!finite(p) || !distinct.insert(p).second) throw std::invalid_argument("vertices must be finite and distinct");
  for (std::size_t c = 0; c < s.cells.size(); ++c) {
    const auto& cell = s.cells[c];
    const auto& r = cell.vertices;
    if (r.size() < 3 || std::set<std::size_t>(r.begin(), r.end()).size() != r.size())
      throw std::invalid_argument("cell needs at least three unrepeated vertices");
    for (double p : {cell.area_target, cell.perimeter_target, cell.area_modulus, cell.perimeter_modulus})
      if (p < 0 || !std::isfinite(p)) throw std::invalid_argument("invalid elastic parameter");
    Points polygon;
    for (std::size_t i = 0; i < r.size(); ++i) {
      auto a = r[i], b = r[(i + 1) % r.size()];
      if (a >= x.size() || b >= x.size()) throw std::invalid_argument("vertex index out of range");
      if (!t.owner.emplace(Edge{a, b}, c).second) throw std::invalid_argument("edge orientation or incidence conflict");
      polygon.push_back(x[a]);
      t.edges.insert(edge(a, b));
      t.stars[a].push_back(c);
      links[a].emplace(b, r[(i + r.size() - 1) % r.size()]);
    }
    // Translate before the shoelace sum to handle a distant coordinate origin.
    Points local;
    for (auto p : polygon)
      local.push_back(delta(p, polygon.front()));
    const auto area = physis::computational_geometry::ring_area(local);
    if (!std::isfinite(area) || area <= 0) throw std::domain_error("cell must have positive signed area");
    for (std::size_t i = 0; i < x.size(); ++i)
      if (std::find(r.begin(), r.end(), i) == r.end() &&
          physis::computational_geometry::inside_ring(local, delta(x[i], polygon.front())))
        throw std::domain_error("cell contains a foreign vertex");
  }
  std::vector<std::size_t> ends(x.size());
  for (auto it = t.edges.begin(); it != t.edges.end(); ++it) {
    auto [a, b] = *it;
    if (!t.owner.contains({a, b}) || !t.owner.contains({b, a})) {
      ++ends[a];
      ++ends[b];
    }
    const auto v = delta(x[b], x[a]);
    if (!std::isfinite(dot(v, v)) || !(dot(v, v) > 0)) throw std::domain_error("unresolved edge scale");
    for (std::size_t k = 0; k < x.size(); ++k) {
      if (k == a || k == b) continue;
      const auto u = delta(x[k], x[a]);
      if (dot(u, cw(v)) == 0 && dot(u, delta(x[k], x[b])) <= 0) throw std::domain_error("vertex on a nonincident edge");
    }
    for (auto jt = t.edges.begin(); jt != it; ++jt) {
      auto [u, w] = *jt;
      if (physis::computational_geometry::segments_cross(x[a], x[b], x[u], x[w]))
        throw std::domain_error("crossing edges");
    }
  }
  // A full fan and an additional overlapping wedge can still have only
  // two free rays. Traverse the link to require a single cycle or path.
  for (std::size_t i = 0; i < x.size(); ++i) {
    if (t.stars[i].empty() || (ends[i] && ends[i] != 2)) throw std::invalid_argument("disconnected or unused vertex star");
    t.boundary[i] = ends[i] != 0;
    const auto& link = links[i];
    auto start = link.begin()->first;
    if (t.boundary[i]) {
      for (const auto& sector : link)
        if (!t.owner.contains({sector.first, i})) start = sector.first;
    }
    auto current = start;
    std::size_t count = 0;
    do {
      const auto next = link.find(current);
      if (next == link.end()) break;
      current = next->second;
      ++count;
    } while (current != start && count <= link.size());
    if (count != link.size() || (current == start) == t.boundary[i])
      throw std::invalid_argument("disconnected vertex fan");
  }
  return t;
}
} // namespace detail

inline Mechanics evaluate(const Sheet& sheet, const Points& direction = {}) {
  using namespace detail;
  const auto& x = sheet.positions;
  const auto mesh = validate(sheet);
  const bool tangent = !direction.empty();
  if (tangent && (direction.size() != x.size() ||
                  !std::all_of(direction.begin(), direction.end(), [](Point2 d) { return finite(d); })))
    throw std::invalid_argument("invalid perturbation");
  auto d = [&](std::size_t i) { return tangent ? direction[i] : Point2{}; };
  Mechanics result;
  result.forces.resize(x.size());
  if (tangent) result.hessian_vector.resize(x.size());
  for (const auto& cell : sheet.cells) {
    const auto& r = cell.vertices;
    double area = 0, perimeter = 0, da = 0, dp = 0;
    Points grad_area, grad_perimeter, delta_area, delta_perimeter;
    for (std::size_t j = 0; j < r.size(); ++j) {
      auto i = r[j], a = r[(j + r.size() - 1) % r.size()], b = r[(j + 1) % r.size()];
      const auto g = times(.5, cw(delta(x[b], x[a])));
      grad_area.push_back(g);
      delta_area.push_back(times(.5, cw(delta(d(b), d(a)))));
      area += .5 * dot(delta(x[i], x[r.front()]), cw(delta(x[b], x[r.front()])));
      perimeter += length(delta(x[i], x[b]));
      Point2 p{}, q{};
      for (auto k : {a, b}) {
        const auto v = delta(x[i], x[k]), dv = delta(d(i), d(k));
        const auto l = length(v);
        const auto unit = times(1 / l, v);
        axpy(p, 1, unit);
        axpy(q, 1 / l, delta(dv, times(dot(unit, dv), unit)));
      }
      grad_perimeter.push_back(p);
      delta_perimeter.push_back(q);
      // Subtract the rigid translation before summing the two derivatives.
      const auto displacement = delta(d(i), d(r.front()));
      da += dot(g, displacement);
      dp += dot(p, displacement);
    }
    const double ka = cell.area_modulus, kp = cell.perimeter_modulus;
    const double pa = ka * (area - cell.area_target), pp = kp * (perimeter - cell.perimeter_target);
    result.area.push_back(area);
    result.perimeter.push_back(perimeter);
    result.pressure.push_back(-pa);
    result.contractility.push_back(pp);
    result.area_energy += .5 * pa * (area - cell.area_target);
    result.perimeter_energy += .5 * pp * (perimeter - cell.perimeter_target);
    for (std::size_t j = 0; j < r.size(); ++j) {
      auto i = r[j];
      axpy(result.forces[i], -pa, grad_area[j]);
      axpy(result.forces[i], -pp, grad_perimeter[j]);
      if (tangent) {
        auto& h = result.hessian_vector[i];
        axpy(h, ka * da, grad_area[j]);
        axpy(h, kp * dp, grad_perimeter[j]);
        axpy(h, pa, delta_area[j]);
        axpy(h, pp, delta_perimeter[j]);
      }
    }
  }
  for (auto [a, b] : mesh.edges) {
    bool shared = mesh.owner.contains({a, b}) && mesh.owner.contains({b, a});
    if (shared)
      ++result.interior_edges;
    else
      ++result.boundary_edges;
    const auto tension = shared ? sheet.interior_tension : sheet.boundary_tension;
    const auto v = delta(x[b], x[a]);
    const auto l = length(v);
    const auto unit = times(1 / l, v);
    result.edge_energy += tension * l;
    axpy(result.forces[a], tension, unit);
    axpy(result.forces[b], -tension, unit);
    if (tangent) {
      const auto dv = delta(d(b), d(a));
      const auto projection = delta(dv, times(dot(dv, unit), unit));
      axpy(result.hessian_vector[a], -tension / l, projection);
      axpy(result.hessian_vector[b], tension / l, projection);
    }
  }
  auto valid = [](Point2 p) { return finite(p); };
  if (!std::isfinite(result.energy()) || !std::all_of(result.forces.begin(), result.forces.end(), valid) ||
      !std::all_of(result.hessian_vector.begin(), result.hessian_vector.end(), valid))
    throw std::overflow_error("mechanical response outside finite range");
  return result;
}

struct Relaxation {
  Sheet sheet;
  std::vector<double> energies;
  double max_force = 0;
  bool converged = false;
};

// Armijo backtracking on the free coordinates. An invalid trial geometry
// never replaces a valid sheet. No topology changes are implicit.
inline Relaxation relax(Sheet sheet, const Ring& pinned = {}, std::size_t steps = 500, double tolerance = 1e-8,
                        double step = .1) {
  if (!std::isfinite(step) || step <= 0 || !std::isfinite(tolerance) || tolerance < 0)
    throw std::invalid_argument("invalid relaxation parameters");
  std::vector<bool> fixed(sheet.positions.size());
  for (auto i : pinned)
    fixed.at(i) = true;
  auto current = evaluate(sheet);
  Relaxation out{std::move(sheet), {current.energy()}};
  for (std::size_t k = 0;; ++k) {
    double norm2 = 0;
    out.max_force = 0;
    for (std::size_t i = 0; i < fixed.size(); ++i)
      if (!fixed[i]) {
        const auto f = current.forces[i];
        norm2 += detail::dot(f, f);
        out.max_force = std::max(out.max_force, detail::length(f));
      }
    if (out.max_force <= tolerance || k == steps) {
      out.converged = out.max_force <= tolerance;
      return out;
    }
    double h = step;
    bool accepted = false;
    for (int attempt = 0; attempt < 64; ++attempt, h *= .5) {
      Sheet trial = out.sheet;
      for (std::size_t i = 0; i < fixed.size(); ++i)
        if (!fixed[i]) detail::axpy(trial.positions[i], h, current.forces[i]);
      try {
        auto next = evaluate(trial);
        if (next.energy() < current.energy() && next.energy() <= current.energy() - 1e-4 * h * norm2) {
          out.sheet = std::move(trial);
          current = std::move(next);
          out.energies.push_back(current.energy());
          accepted = true;
          break;
        }
      } catch (const std::domain_error&) {
      } catch (const std::invalid_argument&) {
      } catch (const std::overflow_error&) {
      }
    }
    if (!accepted) return out;
  }
}

// A T1 exchange replaces the two cells incident to uv by the two opposite
// ones. Rotate the edge counterclockwise about its midpoint.
inline Sheet exchange(Sheet s, std::size_t u, std::size_t v, double new_length) {
  using namespace detail;
  const auto mesh = validate(s);
  if (!(new_length > 0) || !std::isfinite(new_length) || !mesh.owner.contains({u, v}) || !mesh.owner.contains({v, u}))
    throw std::invalid_argument("exchange needs an interior edge and a positive new length");
  auto left = mesh.owner.at({u, v}), right = mesh.owner.at({v, u});
  auto opposite = [&](std::size_t i) {
    if (mesh.boundary[i] || mesh.stars[i].size() != 3)
      throw std::invalid_argument("exchange needs two trivalent interior vertices");
    for (auto c : mesh.stars[i])
      if (c != left && c != right) return c;
    throw std::invalid_argument("missing opposite cell");
  };
  auto a = opposite(u), b = opposite(v);
  auto& first = s.cells[a].vertices;
  auto& second = s.cells[b].vertices;
  for (auto i : first)
    if (std::find(second.begin(), second.end(), i) != second.end())
      throw std::invalid_argument("opposite cells already touch");
  if (s.cells[left].vertices.size() < 4 || s.cells[right].vertices.size() < 4)
    throw std::invalid_argument("exchange would collapse a cell");
  std::erase(s.cells[left].vertices, u);
  std::erase(s.cells[right].vertices, v);
  first.insert(std::find(first.begin(), first.end(), u) + 1, v);
  second.insert(std::find(second.begin(), second.end(), v) + 1, u);
  const auto e = delta(s.positions[v], s.positions[u]);
  auto centre = s.positions[u];
  axpy(centre, .5, e);
  const auto arm = times(.5 * new_length / length(e), cw(e));
  s.positions[u] = centre;
  axpy(s.positions[u], 1, arm);
  s.positions[v] = delta(centre, arm);
  validate(s);
  return s;
}

// Split by an oriented line through origin with a given normal. Require
// exactly two transverse crossings. Insert each new vertex on BOTH sides
// of its old edge. Partition targets by area and square root of area.
inline Sheet divide_cell(Sheet s, std::size_t index, Point2 origin, Point2 normal) {
  using namespace detail;
  const auto mesh = validate(s);
  if (index >= s.cells.size() || !detail::finite(origin) || !detail::finite(normal) || !(length(normal) > 0))
    throw std::invalid_argument("invalid division plane");
  // Only the direction defines the plane. Normalizing first prevents
  // overflows in the difference of the two signed edge distances.
  const auto scale = std::max(std::abs(normal[0]), std::abs(normal[1]));
  for (auto& value : normal)
    value /= scale;
  const auto parent = s.cells[index];
  const auto& ring = parent.vertices;
  std::array<Ring, 2> parts;
  int crossings = 0;
  for (std::size_t i = 0; i < ring.size(); ++i) {
    const auto a = ring[i], b = ring[(i + 1) % ring.size()];
    const double u = dot(normal, delta(s.positions[a], origin)), v = dot(normal, delta(s.positions[b], origin));
    if (!std::isfinite(u) || !std::isfinite(v) || u == 0 || v == 0)
      throw std::domain_error("division line must miss all cell vertices");
    parts[u > 0].push_back(a);
    if ((u > 0) == (v > 0)) continue;
    ++crossings;
    const auto split = s.positions.size();
    const auto vector = delta(s.positions[b], s.positions[a]);
    auto p = s.positions[a];
    axpy(p, u / (u - v), vector);
    s.positions.push_back(p);
    for (auto& r : parts)
      r.push_back(split);
    if (auto it = mesh.owner.find({b, a}); it != mesh.owner.end()) {
      auto& other = s.cells[it->second].vertices;
      other.insert(std::find(other.begin(), other.end(), b) + 1, split);
    }
  }
  if (crossings != 2) throw std::domain_error("expected a single chord across the cell");
  auto area = [&](const Ring& r) {
    Points p;
    for (auto i : r)
      p.push_back(delta(s.positions[i], s.positions[r.front()]));
    return physis::computational_geometry::ring_area(p);
  };
  const auto total = area(ring);
  auto daughter = [&](const Ring& r) {
    auto child = parent;
    child.vertices = r;
    double fraction = area(r) / total;
    child.area_target *= fraction;
    child.perimeter_target *= std::sqrt(fraction);
    return child;
  };
  s.cells[index] = daughter(parts[0]);
  s.cells.push_back(daughter(parts[1]));
  validate(s);
  return s;
}
} // namespace developmental_biology::tissues
