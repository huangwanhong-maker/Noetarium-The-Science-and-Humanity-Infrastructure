// Molecules as labelled graphs: atoms, bonds, valence, formulae, Kekulé forms and a key that resonance does not change.
//
// A molecule's constitution is a graph: its vertices are atoms (an element, a formal charge, the hydrogens attached and not drawn,
// an isotope if stated) and its edges bonds of order 1, 2 or 3. An aromatic bond, as SMILES writes one, is a bond whose order is
// not yet said; kekulized() says it. Stereochemistry is not held: two stereoisomers are one constitution.
//
// - Valence. The valence of an atom is the sum of its bond orders and its hydrogens. The normal valences of the elements that SMILES
//   writes without brackets are OpenSMILES's (B 3; C 4; N 3, 5; O 2; P 3, 5; S 2, 4, 6; F, Cl, Br, I 1; OpenSMILES specification
//   1.0, §3.1.5, "Organic subset"), with Si 4, As 3, 5 and Se 2, 4, 6 beside them; a charged atom takes those of the element with
//   the same number of electrons (N⁺ as C, O⁻ as F), which is the octet rule and no more.
// - Kekulé forms. An aromatic atom needs one double bond in its ring system when the least normal valence that holds what it
//   already carries (aromatic bonds counted once, other bonds by their order, and its hydrogens) leaves a place free. The double
//   bonds are a perfect matching of the atoms that need one over the aromatic bonds between them; when there is none the input is
//   refused (it is not a closed-shell aromatic system as written).
// - Resonance. Two Kekulé structures of benzene are one molecule. standard() makes the choice canonical: the atoms that hold
//   exactly one double bond in a ring, to an atom that also does, are matched again over the ring bonds between them, taking the
//   first perfect matching in the canonical order of the molecule with those bonds left unsaid (morphe's canonical labelling). The
//   result is a function of the molecule up to isomorphism and up to the placing of such double bonds. key() is the canonical code
//   of the molecule with those bonds left unsaid: equal for two molecules exactly when they are the same up to that placing.
//   *Caveat.* This identifies bond-shift isomers (the two forms of cyclooctatetraene), as writing aromatic bonds does, and does not
//   move charges: the two forms of an amide's resonance are two keys.
//
// Sources: Weininger (1988), J. Chem. Inf. Comput. Sci. 28, 31–36; James et al., OpenSMILES specification 1.0 (2016),
// opensmiles.org; the Hill order of formulae, Hill (1900), J. Am. Chem. Soc. 22, 478–494.

#pragma once

#include <morphe/combinatorics/blocks.hpp>
#include <morphe/combinatorics/labelling.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace molecular_science::graphs {

inline constexpr std::array<const char*, 119> symbols = {
    "*",  "H",  "He", "Li", "Be", "B",  "C",  "N",  "O",  "F",  "Ne", "Na", "Mg", "Al", "Si", "P",  "S",  "Cl", "Ar", "K",  "Ca", "Sc", "Ti", "V",
    "Cr", "Mn", "Fe", "Co", "Ni", "Cu", "Zn", "Ga", "Ge", "As", "Se", "Br", "Kr", "Rb", "Sr", "Y",  "Zr", "Nb", "Mo", "Tc", "Ru", "Rh", "Pd", "Ag",
    "Cd", "In", "Sn", "Sb", "Te", "I",  "Xe", "Cs", "Ba", "La", "Ce", "Pr", "Nd", "Pm", "Sm", "Eu", "Gd", "Tb", "Dy", "Ho", "Er", "Tm", "Yb", "Lu",
    "Hf", "Ta", "W",  "Re", "Os", "Ir", "Pt", "Au", "Hg", "Tl", "Pb", "Bi", "Po", "At", "Rn", "Fr", "Ra", "Ac", "Th", "Pa", "U",  "Np", "Pu", "Am",
    "Cm", "Bk", "Cf", "Es", "Fm", "Md", "No", "Lr", "Rf", "Db", "Sg", "Bh", "Hs", "Mt", "Ds", "Rg", "Cn", "Nh", "Fl", "Mc", "Lv", "Ts", "Og"};

// The atomic number of a symbol; 0 when it is none.
inline int atomic_number(std::string_view symbol) {
  for (int z = 1; z < 119; z++)
    if (symbol == symbols[static_cast<std::size_t>(z)]) return z;
  return 0;
}

// The normal valences of an element carrying a charge: those of the neutral element with as many electrons. Empty when the
// rule says nothing (a metal, a noble gas).
inline std::vector<int> normal_valences(int element, int charge = 0) {
  switch (element - charge) {
    case 1: return {1};
    case 5: return {3};
    case 6: return {4};
    case 7: return {3, 5};
    case 8: return {2};
    case 9: return {1};
    case 14: return {4};
    case 15: return {3, 5};
    case 16: return {2, 4, 6};
    case 17: return {1};
    case 33: return {3, 5};
    case 34: return {2, 4, 6};
    case 35: return {1};
    case 53: return {1};
    default: return {};
  }
}

struct Atom {
  int element = 6;
  int charge = 0;
  int hydrogens = 0;      // attached and not drawn
  bool aromatic = false;  // written as aromatic, its double bonds not yet placed
  int isotope = 0;        // 0: not stated
  friend bool operator==(const Atom&, const Atom&) = default;
};

struct Bond {
  std::size_t a = 0, b = 0;
  int order = 1;
  bool aromatic = false;  // its order not yet said (it is counted as 1 meanwhile)
  friend bool operator==(const Bond&, const Bond&) = default;
};

struct Molecule {
  std::vector<Atom> atoms;
  std::vector<Bond> bonds;
};

// The sum of an atom's bond orders (an aromatic bond counted once).
inline std::vector<int> bond_sums(const Molecule& M) {
  std::vector<int> sum(M.atoms.size(), 0);
  for (const auto& b : M.bonds) sum[b.a] += b.order, sum[b.b] += b.order;
  return sum;
}

// The molecular formula in Hill's order, with the charge.
inline std::string formula(const Molecule& M) {
  std::map<std::string, int> count;
  int charge = 0;
  for (const auto& a : M.atoms) count[symbols[static_cast<std::size_t>(a.element)]]++, count["H"] += a.hydrogens, charge += a.charge;
  if (count["H"] == 0) count.erase("H");
  std::string s;
  const auto put = [&](const std::string& symbol) {
    const auto it = count.find(symbol);
    if (it == count.end()) return;
    s += symbol + (it->second > 1 ? std::to_string(it->second) : "");
    count.erase(it);
  };
  if (count.count("C")) put("C"), put("H");
  while (!count.empty()) put(count.begin()->first);
  if (charge) s += std::string(charge > 0 ? "+" : "-") + (std::abs(charge) > 1 ? std::to_string(std::abs(charge)) : "");
  return s;
}

// The molecule with the hydrogens that are written as atoms folded into the atoms that carry them: a hydrogen with no charge, no
// isotope and one single bond, to an atom that is not a hydrogen. H₂ keeps its two atoms.
inline Molecule folded(const Molecule& M) {
  std::vector<std::size_t> degree(M.atoms.size(), 0), neighbour(M.atoms.size(), SIZE_MAX);
  std::vector<int> order(M.atoms.size(), 0);
  for (const auto& b : M.bonds) degree[b.a]++, degree[b.b]++, neighbour[b.a] = b.b, neighbour[b.b] = b.a, order[b.a] = order[b.b] = b.order;
  std::vector<char> gone(M.atoms.size(), 0);
  Molecule K;
  std::vector<std::size_t> now(M.atoms.size(), SIZE_MAX);
  std::vector<int> more(M.atoms.size(), 0);
  for (std::size_t v = 0; v < M.atoms.size(); v++) {
    const auto& a = M.atoms[v];
    if (a.element == 1 && a.charge == 0 && a.isotope == 0 && a.hydrogens == 0 && degree[v] == 1 && order[v] == 1 && M.atoms[neighbour[v]].element != 1)
      gone[v] = 1, more[neighbour[v]]++;
  }
  for (std::size_t v = 0; v < M.atoms.size(); v++)
    if (!gone[v]) now[v] = K.atoms.size(), K.atoms.push_back(M.atoms[v]), K.atoms.back().hydrogens += more[v];
  for (const auto& b : M.bonds)
    if (!gone[b.a] && !gone[b.b]) K.bonds.push_back({now[b.a], now[b.b], b.order, b.aromatic});
  return K;
}

// The connected parts of a molecule, each atom's part.
inline std::vector<std::size_t> components(const Molecule& M) {
  morphe::combinatorics::Multigraph G{M.atoms.size(), {}};
  for (const auto& b : M.bonds) G.edges.push_back({b.a, b.b});
  return morphe::combinatorics::spanning_forest(G).component;
}

// The bonds that lie on a ring: those that are no bridge.
inline std::vector<char> ring_bonds(const Molecule& M) {
  morphe::combinatorics::Multigraph G{M.atoms.size(), {}};
  for (const auto& b : M.bonds) G.edges.push_back({b.a, b.b});
  const auto B = morphe::combinatorics::blocks(G);
  std::vector<char> ring(M.bonds.size());
  for (std::size_t e = 0; e < M.bonds.size(); e++) ring[e] = !B.bridge[e];
  return ring;
}

namespace detail {

// The first perfect matching of the atoms in `needs` over the given bonds, the atoms taken in the order of `rank` and each
// atom's partners in that order too. Returns the bonds matched, or nothing with ok false.
struct Matching {
  bool ok = false;
  std::vector<char> chosen;  // per bond
};
inline Matching first_matching(const Molecule& M, const std::vector<char>& needs, const std::vector<char>& movable, const std::vector<std::size_t>& rank) {
  const std::size_t n = M.atoms.size();
  std::vector<std::vector<std::pair<std::size_t, std::size_t>>> partners(n);  // (neighbour, bond)
  for (std::size_t e = 0; e < M.bonds.size(); e++)
    if (movable[e] && needs[M.bonds[e].a] && needs[M.bonds[e].b]) {
      partners[M.bonds[e].a].push_back({M.bonds[e].b, e});
      partners[M.bonds[e].b].push_back({M.bonds[e].a, e});
    }
  for (auto& p : partners)
    std::sort(p.begin(), p.end(), [&](const auto& x, const auto& y) { return rank[x.first] < rank[y.first]; });
  std::vector<std::size_t> order;
  for (std::size_t v = 0; v < n; v++)
    if (needs[v]) order.push_back(v);
  std::sort(order.begin(), order.end(), [&](std::size_t x, std::size_t y) { return rank[x] < rank[y]; });
  Matching out;
  out.chosen.assign(M.bonds.size(), 0);
  std::vector<char> matched(n, 0);
  std::size_t steps = 0;
  const auto search = [&](auto&& self, std::size_t from) -> bool {
    while (from < order.size() && matched[order[from]]) from++;
    if (from == order.size()) return true;
    if (++steps > 2000000) return false;
    const std::size_t u = order[from];
    // An atom left with no free partner ends this branch at once.
    for (std::size_t k = from; k < order.size(); k++) {
      const std::size_t v = order[k];
      if (matched[v]) continue;
      bool free = false;
      for (const auto& [w, e] : partners[v]) free = free || !matched[w];
      if (!free) return false;
    }
    for (const auto& [w, e] : partners[u]) {
      if (matched[w]) continue;
      matched[u] = matched[w] = 1, out.chosen[e] = 1;
      if (self(self, from + 1)) return true;
      matched[u] = matched[w] = 0, out.chosen[e] = 0;
    }
    return false;
  };
  out.ok = search(search, 0);
  return out;
}

inline std::string charge_text(int charge) {
  if (charge == 0) return "";
  return std::string(charge > 0 ? "+" : "-") + (std::abs(charge) > 1 ? std::to_string(std::abs(charge)) : "");
}

}  // namespace detail

struct Result {
  bool ok = false;
  std::string why;
  Molecule molecule;
};

// The molecule with its aromatic bonds given orders.
inline Result kekulized(const Molecule& M) {
  Result out;
  out.molecule = M;
  const std::size_t n = M.atoms.size();
  const auto sum = bond_sums(M);
  std::vector<char> needs(n, 0), movable(M.bonds.size(), 0);
  bool any = false;
  for (std::size_t e = 0; e < M.bonds.size(); e++) movable[e] = M.bonds[e].aromatic, any = any || M.bonds[e].aromatic;
  for (std::size_t v = 0; v < n; v++) {
    if (!M.atoms[v].aromatic) continue;
    any = true;
    bool in_aromatic_bond = false;
    for (const auto& b : M.bonds) in_aromatic_bond = in_aromatic_bond || (b.aromatic && (b.a == v || b.b == v));
    if (!in_aromatic_bond) continue;
    const int carried = sum[v] + M.atoms[v].hydrogens;
    for (int valence : normal_valences(M.atoms[v].element, M.atoms[v].charge))
      if (valence >= carried) {
        needs[v] = valence > carried;
        break;
      }
  }
  if (any) {
    std::vector<std::size_t> rank(n);
    for (std::size_t v = 0; v < n; v++) rank[v] = v;
    const auto m = detail::first_matching(M, needs, movable, rank);
    std::size_t wanted = 0, got = 0;
    for (auto x : needs) wanted += x;
    for (auto x : m.chosen) got += 2 * x;
    if (!m.ok || wanted != got) return out.why = "the aromatic atoms cannot each be given one double bond", out;
    for (std::size_t e = 0; e < M.bonds.size(); e++)
      if (M.bonds[e].aromatic) out.molecule.bonds[e].order = m.chosen[e] ? 2 : 1, out.molecule.bonds[e].aromatic = false;
    for (auto& a : out.molecule.atoms) a.aromatic = false;
  }
  out.ok = true;
  return out;
}

namespace detail {

// A Kekulé molecule with its movable double bonds left unsaid: the labelled graph, the atoms that hold one, the bonds they move on.
struct Unsaid {
  morphe::combinatorics::LabelledGraph graph;
  std::vector<char> needs, movable;
};
inline Unsaid unsaid(const Molecule& M) {
  const std::size_t n = M.atoms.size();
  const auto ring = ring_bonds(M);
  std::vector<int> doubles(n, 0), triples(n, 0);
  std::vector<std::size_t> partner(n, SIZE_MAX);
  for (std::size_t e = 0; e < M.bonds.size(); e++) {
    if (!ring[e]) continue;
    const auto& b = M.bonds[e];
    if (b.order == 2) doubles[b.a]++, doubles[b.b]++, partner[b.a] = b.b, partner[b.b] = b.a;
    if (b.order >= 3) triples[b.a]++, triples[b.b]++;
  }
  Unsaid U;
  U.needs.assign(n, 0), U.movable.assign(M.bonds.size(), 0);
  for (std::size_t v = 0; v < n; v++)
    U.needs[v] = doubles[v] == 1 && triples[v] == 0 && doubles[partner[v]] == 1 && triples[partner[v]] == 0;
  const auto sum = bond_sums(M);
  for (std::size_t v = 0; v < n; v++) {
    const auto& a = M.atoms[v];
    U.graph.vertex.push_back(std::string(symbols[static_cast<std::size_t>(a.element)]) + charge_text(a.charge) + ":" + std::to_string(sum[v] + a.hydrogens) +
                             (a.isotope ? "i" + std::to_string(a.isotope) : "") + (U.needs[v] ? "*" : ""));
  }
  for (std::size_t e = 0; e < M.bonds.size(); e++) {
    const auto& b = M.bonds[e];
    U.movable[e] = ring[e] && b.order <= 2 && U.needs[b.a] && U.needs[b.b];
    U.graph.edges.push_back({b.a, b.b, U.movable[e] ? std::string("m") : std::to_string(b.order)});
  }
  return U;
}

}  // namespace detail

// The molecule in its canonical Kekulé form (see above). Hydrogen counts and charges are kept as given.
inline Result standard(const Molecule& M) {
  Result out = kekulized(M);
  if (!out.ok) return out;
  const auto U = detail::unsaid(out.molecule);
  bool any = false;
  for (auto x : U.needs) any = any || x;
  if (!any) return out;
  const auto form = morphe::combinatorics::canonical_labelling(U.graph);
  std::vector<std::size_t> rank(M.atoms.size());
  for (std::size_t i = 0; i < form.order.size(); i++) rank[form.order[i]] = i;
  const auto m = detail::first_matching(out.molecule, U.needs, U.movable, rank);
  if (!m.ok) return out.ok = false, out.why = "no placing of the ring's double bonds was found", out;
  for (std::size_t e = 0; e < out.molecule.bonds.size(); e++)
    if (U.movable[e]) out.molecule.bonds[e].order = m.chosen[e] ? 2 : 1;
  return out;
}

// A key equal for two molecules exactly when they are the same constitution up to the placing of movable double bonds. The
// molecule must be in a Kekulé form (kekulized() or standard()).
inline std::string key(const Molecule& kekule) { return morphe::combinatorics::canonical_labelling(detail::unsaid(kekule).graph).code; }

// The molecule as a labelled graph: an atom's label is its element (after its isotope, when one is stated), its charge and its
// valence ("C:4", "N+:4", "O-:1", "13C:4"), a bond's its order. The hydrogens are not in the label: they are the valence less the
// bonds.
inline std::string label(const Atom& a, int valence) {
  return (a.isotope ? std::to_string(a.isotope) : "") + std::string(symbols[static_cast<std::size_t>(a.element)]) + detail::charge_text(a.charge) + ":" +
         std::to_string(valence);
}
inline morphe::combinatorics::LabelledGraph graph(const Molecule& kekule) {
  morphe::combinatorics::LabelledGraph G;
  const auto sum = bond_sums(kekule);
  for (std::size_t v = 0; v < kekule.atoms.size(); v++) G.vertex.push_back(label(kekule.atoms[v], sum[v] + kekule.atoms[v].hydrogens));
  for (const auto& b : kekule.bonds) G.edges.push_back({b.a, b.b, std::to_string(b.order)});
  return G;
}

}  // namespace molecular_science::graphs
