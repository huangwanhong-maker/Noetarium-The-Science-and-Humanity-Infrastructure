// Isotope groups for an explicit molecular composition. See chemistry/isotopes/README.md.
#pragma once

#include <molecular_science/graphs/molecule.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace chemistry::isotopes {

struct Nuclide {
  int number;         // nucleons
  double mass;        // neutral atom mass in u
  double probability; // atom fraction, strictly positive within a group
};

struct Group {
  int atoms;
  std::vector<Nuclide> isotopes;
};

// Include adduct atoms in groups. Charge only adjusts electron count.
struct Composition {
  std::vector<Group> groups;
  int charge = 0;
};

inline constexpr double electron_mass_u = 5.485799090441e-4; // CODATA 2022

namespace detail {
inline bool positive(double v) { return v > 0 && std::isfinite(v); }
inline bool nonnegative(double v) { return v >= 0 && std::isfinite(v); }
inline double finite(long double v) {
  const double x = static_cast<double>(v);
  if (!std::isfinite(x)) throw std::overflow_error("isotopes: non-finite result");
  return x;
}

inline long double validate(const Group& g) {
  if (g.atoms < 1 || g.isotopes.empty()) throw std::invalid_argument("isotopes: empty element group");
  long double total = 0;
  int last = 0;
  double mass = 0;
  for (const auto& atom : g.isotopes) {
    if (atom.number <= last || !(atom.mass > mass) || !std::isfinite(atom.mass) || !positive(atom.probability) ||
        atom.probability > 1)
      throw std::invalid_argument("isotopes: invalid mass, order or atom fraction");
    total += atom.probability;
    last = atom.number;
    mass = atom.mass;
  }
  if (std::abs(total - 1) > 1e-12L) throw std::invalid_argument("isotopes: atom fractions must sum to one");
  return total;
}

struct Origin {
  int nominal = 0;
  long double mass = 0;
};
inline Origin origin(const Composition& c) {
  if (c.groups.empty()) throw std::invalid_argument("isotopes: no atoms");
  Origin out{0, -static_cast<long double>(c.charge) * electron_mass_u};
  int maximum = 0;
  long double largest = out.mass;
  for (const auto& g : c.groups) {
    validate(g);
    const auto& low = g.isotopes.front();
    const auto& high = g.isotopes.back();
    if (g.atoms > (std::numeric_limits<int>::max() - maximum) / high.number)
      throw std::length_error("isotopes: molecular nominal mass exceeds integer range");
    maximum += g.atoms * high.number;
    out.nominal += g.atoms * low.number;
    out.mass += static_cast<long double>(g.atoms) * low.mass;
    largest += static_cast<long double>(g.atoms) * high.mass;
  }
  if (!(out.mass > 0)) throw std::invalid_argument("isotopes: nonpositive ion mass");
  finite(largest);
  return out;
}
} // namespace detail

// Representative NIST atomic isotope masses and fractions for the supported elements.
// Change the isotope group for a measured composition, regional variation or an enriched sample.
inline std::vector<Nuclide> natural(int z) {
  switch (z) {
  case 1:
    return {{1, 1.00782503223, .999885}, {2, 2.01410177812, .000115}};
  case 6:
    return {{12, 12., .9893}, {13, 13.00335483507, .0107}};
  case 7:
    return {{14, 14.00307400443, .99636}, {15, 15.00010889888, .00364}};
  case 8:
    return {{16, 15.99491461957, .99757}, {17, 16.99913175650, .00038}, {18, 17.99915961286, .00205}};
  case 9:
    return {{19, 18.99840316273, 1}};
  case 11:
    return {{23, 22.9897692820, 1}};
  case 12:
    return {{24, 23.985041697, .7899}, {25, 24.985836976, .1000}, {26, 25.982592968, .1101}};
  case 13:
    return {{27, 26.98153853, 1}};
  case 14:
    return {{28, 27.97692653465, .92223}, {29, 28.97649466490, .04685}, {30, 29.973770136, .03092}};
  case 15:
    return {{31, 30.97376199842, 1}};
  case 16:
    return {{32, 31.9720711744, .9499}, {33, 32.9714589098, .0075}, {34, 33.967867004, .0425}, {36, 35.96708071, .0001}};
  case 17:
    return {{35, 34.968852682, .7576}, {37, 36.965902602, .2424}};
  case 19:
    return {{39, 38.9637064864, .932581}, {40, 39.963998166, .000117}, {41, 40.9618252579, .067302}};
  case 20:
    return {{40, 39.962590863, .96941}, {42, 41.95861783, .00647}, {43, 42.95876644, .00135},
            {44, 43.95548156, .02086},  {46, 45.9536890, .00004},  {48, 47.95252276, .00187}};
  case 35:
    return {{79, 78.9183376, .5069}, {81, 80.9162897, .4931}};
  case 36:
    return {{78, 77.92036494, .00355}, {80, 79.91637808, .02286},   {82, 81.91348273, .11593},
            {83, 82.91412716, .11500}, {84, 83.9114977282, .56987}, {86, 85.9106106269, .17279}};
  case 54:
    return {{124, 123.9058920, .000952},    {126, 125.9042983, .000890},   {128, 127.9035310, .019102},
            {129, 128.9047808611, .264006}, {130, 129.903509349, .040710}, {131, 130.90508406, .212324},
            {132, 131.9041550856, .269086}, {134, 133.90539466, .104357},  {136, 135.907214484, .088573}};
  default:
    throw std::invalid_argument("isotopes: no built-in abundances for this atomic number");
  }
}

inline Group element(int z, int count = 1, int label = 0) {
  if (count < 1) throw std::invalid_argument("isotopes: positive number of atoms required");
  auto v = natural(z);
  if (label == 0) return {count, std::move(v)};
  for (const auto& atom : v)
    if (atom.number == label) return {count, {{label, atom.mass, 1}}};
  throw std::invalid_argument("isotopes: no built-in mass for the requested isotope");
}

inline Group enriched(int z, int count, std::span<const double> probabilities) {
  const auto atoms = natural(z);
  if (atoms.size() != probabilities.size()) throw std::invalid_argument("isotopes: expected a fraction for each isotope");
  Group g{count, {}};
  for (std::size_t i = 0; i < atoms.size(); ++i) {
    const double p = probabilities[i];
    if (p != 0) g.isotopes.push_back({atoms[i].number, atoms[i].mass, p});
  }
  detail::validate(g);
  return g;
}

// Use the graph itself to retain fixed labels and formal charge. Implicit H is natural hydrogen.
inline Composition composition(const molecular_science::graphs::Molecule& graph) {
  std::map<std::pair<int, int>, int> counts;
  std::int64_t charge = 0;
  const auto add = [&](int z, int label, int n) {
    if (n == 0) return;
    int& count = counts[{z, label}];
    if (n < 0 || n > std::numeric_limits<int>::max() - count) throw std::invalid_argument("isotopes: invalid atom count");
    count += n;
  };
  for (const auto& atom : graph.atoms) {
    add(atom.element, atom.isotope, 1);
    add(1, 0, atom.hydrogens);
    charge += atom.charge;
    if (charge < std::numeric_limits<int>::min() || charge > std::numeric_limits<int>::max())
      throw std::length_error("isotopes: formal charge exceeds integer range");
  }
  Composition out{{}, static_cast<int>(charge)};
  for (const auto& [key, n] : counts)
    out.groups.push_back(element(key.first, n, key.second));
  detail::origin(out);
  return out;
}

inline double mz(double mass, int charge) {
  if (!detail::positive(mass) || charge == 0)
    throw std::invalid_argument("isotopes: m/z requires a positive ion mass and nonzero charge");
  return mass / std::abs(static_cast<double>(charge));
}

struct Moments {
  double lightest_mass;  // all lightest allowed isotopes
  double principal_mass; // most abundant isotope at each site
  double mean_mass;
  double variance; // u^2
};

inline Moments moments(const Composition& c) {
  const auto origin = detail::origin(c);
  long double principal = origin.mass, mean = origin.mass, variance = 0;
  for (auto& g : c.groups) {
    const auto m = detail::validate(g);
    const auto& low = g.isotopes.front();
    const auto it = std::max_element(g.isotopes.begin(), g.isotopes.end(),
                                     [](auto a, auto b) { return a.probability < b.probability; });
    principal += static_cast<long double>(g.atoms) * (it->mass - low.mass);
    long double shift = 0;
    for (const auto& a : g.isotopes)
      shift += a.probability / m * (a.mass - low.mass);
    mean += g.atoms * shift;
    for (const auto& a : g.isotopes) {
      const long double d = (a.mass - low.mass) - shift;
      variance += g.atoms * (a.probability / m) * d * d;
    }
  }
  return {detail::finite(origin.mass), detail::finite(principal), detail::finite(mean), detail::finite(variance)};
}
} // namespace chemistry::isotopes
