// Molecules as words of simplices: the chemistry that syntaxis's stacked words are given.
//
// A molecule is read as a stacked word (syntaxis::stacked): one atom is the root, and every other atom is the apex of a cone over a
// face of what is already there, a vertex, an edge or a triangle. An edge of a cone is a bond (labelled by its order) or virtual
// (the two atoms are not bonded: the edge records that a ring will close between them). A chain grows by cones over vertices, a
// ring opens as a fan of triangles about one of its atoms, and a cage needs tetrahedra.
//
// What is chemical here is the alphabet and the capacity:
//
//   - an atom's label is its element, its formal charge and its valence, "C:4", "N+:4", "O-:1", "S:6" (an isotope, when stated,
//     before the element: "13C:4"): the valence is the sum of its bond orders and its hydrogens, so the hydrogens are not letters,
//     they are what the valence leaves;
//   - a bond's label is its order, "1", "2" or "3", in the canonical Kekulé form (graphs::standard), so that the word of a molecule
//     does not depend on how its aromatic rings were written;
//   - the capacity of an atom is its valence and the weight of a bond its order: a word spells a molecule exactly when no atom
//     carries more than its valence, and then every atom's hydrogens are valence − load. This is the whole of the octet rule the
//     grammar is told; the valences themselves are in the labels it learns.
//
// Stereochemistry is not read (two stereoisomers are one word). The oriented reading, which gives each word a sign at every
// specified stereogenic element and takes the least list over the word's automorphisms, is built only in the study that reported
// this module (research/experiments/2026-12-03-grammar-of-molecules/oriented.py, on RDKit's reading of the stereochemistry),
// since graphs' SMILES reader drops chirality marks; carrying it here waits on stereo descriptors in graphs.
// Molecules of more than one part are refused: a word is connected.

#pragma once

#include <molecular_science/graphs/molecule.hpp>
#include <molecular_science/graphs/smiles.hpp>

#include <syntaxis/stacked/stacked.hpp>

#include <string>
#include <string_view>
#include <vector>

namespace molecular_science::syntax {

struct Label {
  bool ok = false;
  int element = 0, charge = 0, valence = 0, isotope = 0;
};

// "C:4", "N+:4", "O-:1", "Fe+2:2", "13C:4" read back.
inline Label label(const std::string& text) {
  Label out;
  const auto colon = text.find(':');
  if (colon == std::string::npos || colon == 0 || colon + 1 >= text.size()) return out;
  std::size_t first = 0;
  while (first < colon && text[first] >= '0' && text[first] <= '9') out.isotope = out.isotope * 10 + (text[first++] - '0');
  std::size_t i = first;
  while (i < colon && text[i] != '+' && text[i] != '-') i++;
  out.element = graphs::atomic_number(std::string_view(text).substr(first, i - first));
  if (!out.element) return out;
  if (i < colon) {
    const int sign = text[i] == '+' ? 1 : -1;
    int size = 0;
    for (std::size_t k = i + 1; k < colon; k++) {
      if (text[k] < '0' || text[k] > '9') return out;
      size = size * 10 + (text[k] - '0');
    }
    out.charge = sign * (size ? size : 1);
  }
  for (std::size_t k = colon + 1; k < text.size(); k++) {
    if (text[k] < '0' || text[k] > '9') return out;
    out.valence = out.valence * 10 + (text[k] - '0');
  }
  out.ok = true;
  return out;
}

// The capacity of an atom is its valence, the weight of a bond its order.
inline syntaxis::stacked::Capacity capacity() {
  syntaxis::stacked::Capacity c;
  c.of_vertex = [](const std::string& text) { return static_cast<long>(label(text).valence); };
  c.of_edge = [](const std::string& text) { return text.empty() ? 0L : static_cast<long>(text[0] - '0'); };
  return c;
}

// The features a grammar of molecules reads: syntaxis's, with the capacity above.
inline syntaxis::stacked::Features features() {
  syntaxis::stacked::Features f;
  f.capacity = capacity();
  return f;
}

struct Reading {
  bool ok = false;
  std::string why;
  graphs::Molecule molecule;  // in its canonical Kekulé form
  syntaxis::stacked::Reading reading;
};

// A molecule as a word.
inline Reading read(const graphs::Molecule& M, const syntaxis::stacked::ReadOptions& options = {}) {
  Reading out;
  const auto s = graphs::standard(M);
  if (!s.ok) return out.why = s.why, out;
  out.molecule = s.molecule;
  const auto parts = graphs::components(out.molecule);
  for (auto p : parts)
    if (p != 0) return out.why = "more than one part", out;
  out.reading = syntaxis::stacked::read(graphs::graph(out.molecule), options);
  out.ok = out.reading.ok;
  if (!out.ok) out.why = out.reading.why;
  return out;
}
inline Reading read(std::string_view smiles, const syntaxis::stacked::ReadOptions& options = {}) {
  const auto m = graphs::molecule(smiles);
  if (!m.ok) {
    Reading out;
    return out.why = m.why, out;
  }
  return read(m.molecule, options);
}

// The molecule a word spells: refused when a label is not an atom's or a bond's, or when an atom carries more than its valence.
// A hydrogen that the word holds as a vertex is folded into the atom that carries it, as the reader of SMILES does.
inline graphs::Result molecule(const syntaxis::stacked::Word& W) {
  graphs::Result out;
  std::vector<int> valence;
  for (const auto& text : W.vertex) {
    const auto l = label(text);
    if (!l.ok) return out.why = "a label that is no atom's: " + text, out;
    graphs::Atom a;
    a.element = l.element, a.charge = l.charge, a.isotope = l.isotope, a.hydrogens = 0;
    out.molecule.atoms.push_back(a), valence.push_back(l.valence);
  }
  std::vector<int> load(W.vertex.size(), 0);
  for (std::size_t i = 1; i < W.cone.size(); i++)
    for (std::size_t k = 0; k < W.cone[i].base.size(); k++) {
      const auto& e = W.cone[i].edge[k];
      if (e.empty()) continue;
      if (e != "1" && e != "2" && e != "3") return out.why = "a label that is no bond's: " + e, out;
      const int order = e[0] - '0';
      out.molecule.bonds.push_back({W.cone[i].base[k], i, order, false});
      load[W.cone[i].base[k]] += order, load[i] += order;
    }
  for (std::size_t v = 0; v < W.vertex.size(); v++) {
    if (load[v] > valence[v]) return out.why = "an atom carries more than its valence: " + W.vertex[v], out;
    out.molecule.atoms[v].hydrogens = valence[v] - load[v];
  }
  out.molecule = graphs::folded(out.molecule);
  out.ok = true;
  return out;
}

}  // namespace molecular_science::syntax
