// Rotational spectra in the Leiden Atomic and Molecular Database format.
// Tables retain the original units. Indices become zero based on input.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <istream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <molecular_science/thermochemistry/ideal_gas.hpp>

namespace astrochemistry::lines {
using molecular_science::thermochemistry::kelvin_per_cm;
namespace si = physis::units::si;

struct Level {
  double inverse_cm, weight;
};
struct Transition {
  std::size_t upper, lower;
  double einstein_a, ghz;
};
struct Collision {
  std::size_t upper, lower;
  std::vector<double> rate; // downward cm³/s
};
struct Partner {
  int id; // LAMDA collider number, e.g. 2 = para-H₂, 3 = ortho-H₂
  std::vector<double> temperature;
  std::vector<Collision> collisions;
};
struct Species {
  std::string name;
  double mass_da;
  std::vector<Level> levels;
  std::vector<Transition> lines;
  std::vector<Partner> partners;

  void validate() const {
    const auto positive = [](double v) { return v > 0 && std::isfinite(v); };
    if (name.empty() || !positive(mass_da) || levels.size() < 2 || levels.size() > 2048 || lines.empty())
      throw std::invalid_argument("invalid species or unsupported level count");
    double last = -1;
    for (auto [e, g] : levels) {
      if (!std::isfinite(e) || e < 0 || e < last || !positive(g))
        throw std::invalid_argument("expected ordered levels with positive weights");
      last = e;
    }
    std::set<std::pair<std::size_t, std::size_t>> seen;
    auto gap = [&](std::size_t u, std::size_t l) {
      if (u >= levels.size() || l >= u || !(levels[u].inverse_cm > levels[l].inverse_cm) || !seen.emplace(u, l).second)
        throw std::invalid_argument("invalid or duplicate transition");
      return levels[u].inverse_cm - levels[l].inverse_cm;
    };
    for (auto [u, l, a, nu] : lines) {
      const double expected = gap(u, l) * si::speed_of_light * 1e-7;
      if (!positive(a) || !positive(nu) || std::abs(expected / nu - 1) > 1e-3)
        throw std::invalid_argument("inconsistent line strength or frequency");
    }
    std::set<int> ids;
    for (const auto& p : partners) {
      if (p.id <= 0 || !ids.insert(p.id).second || p.temperature.empty() || p.collisions.empty())
        throw std::invalid_argument("invalid or duplicate collision partner");
      last = 0;
      for (double t : p.temperature) {
        if (!(positive(t) && t > last)) throw std::invalid_argument("invalid temperature grid");
        last = t;
      }
      seen.clear();
      for (const auto& c : p.collisions) {
        gap(c.upper, c.lower);
        if (c.rate.size() != p.temperature.size() ||
            !std::ranges::all_of(c.rate, [](double v) { return std::isfinite(v) && v >= 0; }))
          throw std::invalid_argument("invalid downward rates");
      }
    }
  }
};

// One row per transition, energies in cm⁻¹ and frequencies in GHz. Ignore quantum
// labels, optional upper-state energies and descriptive fields after collider IDs.
inline Species read_lamda(std::istream& input) {
  std::string line;
  std::size_t lineno = 0;
  auto next = [&]() {
    while (std::getline(input, line)) {
      ++lineno;
      const auto start = line.find_first_not_of(" \t\r");
      if (start == std::string::npos || line[start] == '!' || line[start] == '#') continue;
      return std::istringstream(line.substr(start, line.find_last_not_of(" \t\r") - start + 1));
    }
    throw std::invalid_argument("truncated LAMDA table after row " + std::to_string(lineno));
  };
  auto require = [&](bool ok) {
    if (!ok) throw std::invalid_argument("malformed LAMDA row " + std::to_string(lineno));
  };
  auto count = [&](std::size_t max) {
    long long x;
    require(bool(next() >> x) && x >= 0 && static_cast<std::size_t>(x) <= max);
    return static_cast<std::size_t>(x);
  };
  Species s{};
  s.name = next().str();
  require(bool(next() >> s.mass_da));
  auto n = count(2048);
  for (std::size_t i = 1; i <= n; ++i) {
    std::size_t id;
    Level l;
    require(bool(next() >> id >> l.inverse_cm >> l.weight) && id == i);
    s.levels.push_back(l);
  }
  const auto max_pairs = n * (n ? n - 1 : 0) / 2;
  auto nr = count(max_pairs);
  for (std::size_t i = 1; i <= nr; ++i) {
    std::size_t id, u, l;
    double a, ghz;
    require(bool(next() >> id >> u >> l >> a >> ghz) && id == i && u && l);
    s.lines.push_back({u - 1, l - 1, a, ghz});
  }
  auto np = count(128);
  for (std::size_t k = 0; k < np; ++k) {
    Partner p{};
    require(bool(next() >> p.id));
    auto nc = count(max_pairs), nt = count(4096);
    auto temps = next();
    p.temperature.resize(nt);
    for (double& x : p.temperature)
      require(bool(temps >> x));
    require((temps >> std::ws).eof());
    for (std::size_t i = 1; i <= nc; ++i) {
      std::size_t id, u, l;
      auto row = next();
      require(bool(row >> id >> u >> l) && id == i && u && l);
      std::vector<double> rate(nt);
      for (double& v : rate)
        require(bool(row >> v));
      require((row >> std::ws).eof());
      p.collisions.push_back({u - 1, l - 1, std::move(rate)});
    }
    s.partners.push_back(std::move(p));
  }
  s.validate();
  return s;
}
inline Species load_lamda(const std::string& file) {
  std::ifstream f(file);
  if (!f) throw std::invalid_argument("cannot open " + file);
  return read_lamda(f);
}
} // namespace astrochemistry::lines
