// SMILES read into molecules and written from them.
//
// Read: the OpenSMILES language without its wildcard and its quadruple bond. Atoms of the organic subset (B, C, N, O, P, S, F, Cl,
// Br, I; b, c, n, o, p, s aromatic) take the hydrogens their lowest normal valence leaves (an aromatic atom one fewer, for the
// double bond it will be given; OpenSMILES 1.0, §3.1.5 and §3.5); bracket atoms state theirs. Branches, ring closures (a digit or
// %nn), dots, isotopes, charges and atom classes are read. Chirality marks (@, @@, @TH1 …) and the directions of bonds (/, \) are
// read and dropped: this module holds constitutions. A bond not written between two aromatic atoms is aromatic when it lies on a
// ring and single when it does not (biphenyl written c1ccccc1c1ccccc1). Hydrogens written as atoms of their own ([H]) are folded
// into the atom that carries them, except in H₂ and where they carry a charge or an isotope.
//
// Every refusal names what was wrong and where. A text that reads is a molecule whose aromatic bonds are not yet placed:
// kekulized() or standard() (molecule.hpp) places them, or says they cannot be.
//
// Written: a Kekulé form (no aromatic atoms), depth first from the atom of least rank, an atom's branches in the order of rank and
// the last without parentheses. With `canonical` the rank is morphe's canonical order of the molecule's labelled graph, so that
// isomorphic Kekulé molecules are written alike; after standard() the text is then a function of the constitution up to the
// placing of movable double bonds. Without it the rank is the atoms' own order.
//
// Sources: Weininger (1988), J. Chem. Inf. Comput. Sci. 28, 31–36; James et al., OpenSMILES specification 1.0 (2016).

#pragma once

#include <molecular_science/graphs/molecule.hpp>

#include <cctype>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace molecular_science::graphs {

namespace detail {

// The hydrogens an atom written without brackets carries.
inline int implicit_hydrogens(int element, int bond_sum, bool aromatic) {
  for (int valence : normal_valences(element))
    if (valence >= bond_sum) return std::max(0, valence - bond_sum - (aromatic ? 1 : 0));
  return 0;
}

inline bool organic(int element) {
  return element == 5 || element == 6 || element == 7 || element == 8 || element == 9 || element == 15 || element == 16 || element == 17 || element == 35 ||
         element == 53;
}

}  // namespace detail

// A SMILES text as a molecule (its aromatic bonds not yet placed).
inline Result molecule(std::string_view text) {
  Result out;
  Molecule& M = out.molecule;
  std::vector<char> bracket;
  const auto fail = [&](const std::string& what, std::size_t at) {
    out.ok = false;
    out.why = what + " at character " + std::to_string(at + 1);
    return out;
  };
  struct Pending {
    int order = 0;  // 0: not written
    bool aromatic = false;
  };
  struct Open {
    std::size_t atom;
    Pending bond;
  };
  std::map<int, Open> ring;
  std::vector<std::size_t> stack;
  std::set<std::pair<std::size_t, std::size_t>> joined;
  std::size_t prev = SIZE_MAX;
  Pending pending;
  bool has_pending = false;
  const auto join = [&](std::size_t a, std::size_t b, Pending p) -> bool {
    if (a == b || !joined.insert({std::min(a, b), std::max(a, b)}).second) return false;
    Bond bond{a, b, 1, false};
    if (p.order == 0) bond.aromatic = M.atoms[a].aromatic && M.atoms[b].aromatic;
    else if (p.aromatic) bond.aromatic = true;
    else bond.order = p.order;
    M.bonds.push_back(bond);
    return true;
  };
  const auto add = [&](Atom a, bool in_bracket, std::size_t at) -> bool {
    M.atoms.push_back(a), bracket.push_back(in_bracket);
    const std::size_t v = M.atoms.size() - 1;
    if (prev != SIZE_MAX && !join(prev, v, pending)) return false;
    (void)at;
    prev = v, pending = {}, has_pending = false;
    return true;
  };
  const std::size_t n = text.size();
  std::size_t i = 0;
  const auto digit = [&](std::size_t k) { return k < n && std::isdigit(static_cast<unsigned char>(text[k])); };
  const auto number = [&]() {
    int value = 0;
    while (digit(i)) value = value * 10 + (text[i++] - '0');
    return value;
  };
  while (i < n) {
    const char c = text[i];
    const std::size_t at = i;
    if (c == '[') {
      i++;
      Atom a;
      a.hydrogens = 0;
      if (digit(i)) a.isotope = number();
      if (i >= n) return fail("an atom in brackets is not closed", at);
      if (text[i] == '*') return fail("a wildcard atom is not a constitution", at);
      if (std::islower(static_cast<unsigned char>(text[i]))) {
        std::string symbol;
        if (text.substr(i, 2) == "se" || text.substr(i, 2) == "as") symbol = std::string(text.substr(i, 2));
        else symbol = std::string(1, text[i]);
        i += symbol.size();
        symbol[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(symbol[0])));
        a.element = atomic_number(symbol);
        a.aromatic = true;
        if (!(a.element == 5 || a.element == 6 || a.element == 7 || a.element == 8 || a.element == 15 || a.element == 16 || a.element == 33 || a.element == 34))
          return fail("no such aromatic atom", at);
      } else {
        int z = 0;
        if (i + 1 < n && std::islower(static_cast<unsigned char>(text[i + 1]))) z = atomic_number(text.substr(i, 2));
        if (z) i += 2;
        else z = atomic_number(text.substr(i, 1)), i += 1;
        if (!z) return fail("no such element", at);
        a.element = z;
      }
      while (i < n && text[i] == '@') {  // chirality, read and dropped
        i++;
        const auto two = text.substr(i, 2);
        if ((two == "TH" || two == "AL" || two == "SP" || two == "TB" || two == "OH") && digit(i + 2)) {
          i += 2;
          number();
        }
      }
      if (i < n && text[i] == 'H') {
        i++;
        a.hydrogens = digit(i) ? number() : 1;
      }
      if (i < n && (text[i] == '+' || text[i] == '-')) {
        const char sign = text[i];
        int size = 0;
        while (i < n && text[i] == sign) size++, i++;
        if (digit(i)) size = number();
        a.charge = sign == '+' ? size : -size;
      }
      if (i < n && text[i] == ':') {
        i++;
        number();
      }
      if (i >= n || text[i] != ']') return fail("an atom in brackets is not closed", at);
      i++;
      if (!add(a, true, at)) return fail("two bonds between one pair of atoms", at);
      continue;
    }
    if (std::isalpha(static_cast<unsigned char>(c))) {
      Atom a;
      const auto two = text.substr(i, 2);
      if (two == "Cl" || two == "Br") a.element = atomic_number(two), i += 2;
      else if (std::isupper(static_cast<unsigned char>(c))) a.element = atomic_number(text.substr(i, 1)), i += 1;
      else a.element = atomic_number(std::string(1, static_cast<char>(std::toupper(static_cast<unsigned char>(c))))), a.aromatic = true, i += 1;
      if (!detail::organic(a.element) || (a.aromatic && (a.element == 9 || a.element == 17 || a.element == 35 || a.element == 53)))
        return fail("an atom outside the organic subset is written in brackets", at);
      if (!add(a, false, at)) return fail("two bonds between one pair of atoms", at);
      continue;
    }
    if (c == '-' || c == '=' || c == '#' || c == ':' || c == '/' || c == '\\') {
      if (prev == SIZE_MAX || has_pending) return fail("a bond with nothing before it", at);
      pending = c == '=' ? Pending{2, false} : c == '#' ? Pending{3, false} : c == ':' ? Pending{1, true} : Pending{1, false};
      has_pending = true;
      i++;
      continue;
    }
    if (c == '$' || c == '~') return fail("a bond this module does not hold", at);
    if (digit(i) || c == '%') {
      if (prev == SIZE_MAX) return fail("a ring closure with no atom before it", at);
      int k = 0;
      if (c == '%') {
        if (!(digit(i + 1) && digit(i + 2))) return fail("a ring number after % has two digits", at);
        k = (text[i + 1] - '0') * 10 + (text[i + 2] - '0'), i += 3;
      } else k = c - '0', i += 1;
      const auto it = ring.find(k);
      if (it == ring.end()) ring[k] = {prev, pending};
      else {
        Pending p = it->second.bond;
        if (pending.order) {
          if (p.order && (p.order != pending.order || p.aromatic != pending.aromatic)) return fail("a ring closure whose two ends disagree", at);
          p = pending;
        }
        if (!join(it->second.atom, prev, p)) return fail("a ring closure onto the same atom or a bond already there", at);
        ring.erase(it);
      }
      pending = {}, has_pending = false;
      continue;
    }
    if (c == '(') {
      if (prev == SIZE_MAX) return fail("a branch with no atom before it", at);
      stack.push_back(prev), i++;
      continue;
    }
    if (c == ')') {
      if (stack.empty() || has_pending) return fail("a branch closed that was not opened", at);
      prev = stack.back(), stack.pop_back(), i++;
      continue;
    }
    if (c == '.') {
      if (prev == SIZE_MAX || has_pending) return fail("a dot with nothing before it", at);
      prev = SIZE_MAX, i++;
      continue;
    }
    return fail("a character that is not SMILES", at);
  }
  if (M.atoms.empty()) return fail("no atom", 0);
  if (has_pending) return fail("a bond with nothing after it", n - 1);
  if (prev == SIZE_MAX) return fail("a dot with nothing after it", n - 1);
  if (!stack.empty()) return fail("a branch is not closed", n - 1);
  if (!ring.empty()) return fail("a ring is not closed", n - 1);
  // Aromatic bonds off every ring are single; aromatic atoms on no ring are refused.
  {
    const auto on_ring = ring_bonds(M);
    std::vector<char> ringed(M.atoms.size(), 0);
    for (std::size_t e = 0; e < M.bonds.size(); e++) {
      if (!on_ring[e]) M.bonds[e].aromatic = false;
      else ringed[M.bonds[e].a] = ringed[M.bonds[e].b] = 1;
    }
    for (std::size_t v = 0; v < M.atoms.size(); v++)
      if (M.atoms[v].aromatic && !ringed[v]) return fail("an aromatic atom on no ring", 0);
  }
  const auto sum = bond_sums(M);
  for (std::size_t v = 0; v < M.atoms.size(); v++)
    if (!bracket[v]) M.atoms[v].hydrogens = detail::implicit_hydrogens(M.atoms[v].element, sum[v], M.atoms[v].aromatic);
  M = folded(M);
  out.ok = true;
  return out;
}

// A Kekulé molecule as SMILES.
inline std::string smiles(const Molecule& M, bool canonical = true) {
  const std::size_t n = M.atoms.size();
  if (n == 0) return "";
  std::vector<std::size_t> rank(n);
  for (std::size_t v = 0; v < n; v++) rank[v] = v;
  if (canonical) {
    const auto form = morphe::combinatorics::canonical_labelling(graph(M));
    for (std::size_t i = 0; i < n; i++) rank[form.order[i]] = i;
  }
  std::vector<std::vector<std::pair<std::size_t, std::size_t>>> around(n);  // (neighbour, bond)
  for (std::size_t e = 0; e < M.bonds.size(); e++) around[M.bonds[e].a].push_back({M.bonds[e].b, e}), around[M.bonds[e].b].push_back({M.bonds[e].a, e});
  for (auto& a : around)
    std::sort(a.begin(), a.end(), [&](const auto& x, const auto& y) { return rank[x.first] < rank[y.first]; });
  std::vector<std::size_t> start(n);
  for (std::size_t v = 0; v < n; v++) start[v] = v;
  std::sort(start.begin(), start.end(), [&](std::size_t a, std::size_t b) { return rank[a] < rank[b]; });
  // First pass: the tree and the bonds that close rings.
  std::vector<std::size_t> seen(n, SIZE_MAX);  // the order of visit
  std::vector<char> tree(M.bonds.size(), 0), back(M.bonds.size(), 0);
  std::size_t clock = 0;
  const auto visit = [&](auto&& self, std::size_t v) -> void {
    seen[v] = clock++;
    for (const auto& [w, e] : around[v]) {
      if (tree[e] || back[e]) continue;
      if (seen[w] == SIZE_MAX) tree[e] = 1, self(self, w);
      else back[e] = 1;
    }
  };
  const auto sum = bond_sums(M);
  const auto atom_text = [&](std::size_t v) {
    const auto& a = M.atoms[v];
    const std::string symbol = symbols[static_cast<std::size_t>(a.element)];
    if (detail::organic(a.element) && a.charge == 0 && a.isotope == 0 && a.hydrogens == detail::implicit_hydrogens(a.element, sum[v], false)) return symbol;
    return "[" + (a.isotope ? std::to_string(a.isotope) : "") + symbol + (a.hydrogens ? "H" + (a.hydrogens > 1 ? std::to_string(a.hydrogens) : "") : "") +
           detail::charge_text(a.charge) + "]";
  };
  const auto bond_text = [&](std::size_t e) { return M.bonds[e].order == 2 ? "=" : M.bonds[e].order == 3 ? "#" : ""; };
  std::string out;
  std::map<std::size_t, int> number_of;  // per ring bond, while open
  std::set<int> used;
  const auto digits = [](int k) { return k < 10 ? std::to_string(k) : "%" + std::to_string(k); };
  const auto write = [&](auto&& self, std::size_t v, std::size_t from) -> void {
    out += atom_text(v);
    std::vector<int> closing;
    for (const auto& [w, e] : around[v]) {
      if (!back[e]) continue;
      if (seen[w] > seen[v]) {  // opened here
        int k = 1;
        while (used.count(k)) k++;
        used.insert(k), number_of[e] = k;
        out += bond_text(e) + digits(k);
      } else {
        out += digits(number_of[e]);
        closing.push_back(number_of[e]);
      }
    }
    for (int k : closing) used.erase(k);
    std::vector<std::pair<std::size_t, std::size_t>> children;
    for (const auto& [w, e] : around[v])
      if (tree[e] && e != from && seen[w] > seen[v]) children.push_back({w, e});
    for (std::size_t k = 0; k < children.size(); k++) {
      const bool last = k + 1 == children.size();
      if (!last) out += "(";
      out += bond_text(children[k].second);
      self(self, children[k].first, children[k].second);
      if (!last) out += ")";
    }
  };
  bool first = true;
  for (auto v : start) {
    if (seen[v] != SIZE_MAX) continue;
    if (!first) out += ".";
    first = false;
    visit(visit, v);
    write(write, v, SIZE_MAX);
  }
  return out;
}

}  // namespace molecular_science::graphs
