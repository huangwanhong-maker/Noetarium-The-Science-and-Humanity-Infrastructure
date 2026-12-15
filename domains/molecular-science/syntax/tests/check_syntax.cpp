// Checks of molecular_science/syntax: molecules as words of simplices.
//
// - Labels: "C:4", "N+:4", "O-:1", "Fe+2:2" read back; what is no label refused.
// - By hand: ethanol is three cones over vertices; benzene one cone over a vertex and four over edges with three virtual edges
//   (a fan), its six atoms "C:4"; cubane is refused (no connected order within bases of three) and adamantane needs tetrahedra; a
//   molecule of two parts is refused; a word whose carbon carries five
//   bonds spells no molecule.
// - On the fixture's molecules (graphs/tests/fixtures/rdkit.tsv, 1,303 of one part): every one but cubane reads within bases of three; the
//   word spells the molecule again (the same key, the same hydrogens); its cycles are triangles + 2 tetrahedra − virtual edges;
//   three other writings of the molecule read as the very same word.
// - A grammar of the fixture's words: every word drawn from the grammar that is told the room and conditioned on it spells a
//   molecule, and what it spells is written and read back as itself; the context-free grammar draws words that overload an atom.

#include <molecular_science/syntax/words.hpp>

#include <syntaxis/stacked/grammar.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace molecular_science;

namespace {

std::vector<std::string> split(const std::string& line) {
  std::vector<std::string> out;
  std::stringstream in(line);
  std::string cell;
  while (std::getline(in, cell, '\t')) out.push_back(cell);
  return out;
}

int hydrogens(const graphs::Molecule& M) {
  int h = 0;
  for (const auto& a : M.atoms) h += a.hydrogens;
  return h;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  {
    const auto a = syntax::label("C:4"), b = syntax::label("N+:4"), c = syntax::label("O-:1"), d = syntax::label("Fe+2:2"), e = syntax::label("Cl:1");
    s.require("labels read back: element, charge and valence",
              a.ok && a.element == 6 && a.charge == 0 && a.valence == 4 && b.ok && b.element == 7 && b.charge == 1 && b.valence == 4 && c.ok &&
                  c.element == 8 && c.charge == -1 && c.valence == 1 && d.ok && d.element == 26 && d.charge == 2 && d.valence == 2 && e.ok && e.element == 17);
    s.require("what is no label is refused",
              !syntax::label("C").ok && !syntax::label(":4").ok && !syntax::label("Xx:1").ok && !syntax::label("C:").ok && !syntax::label("C+x:4").ok &&
                  !syntax::label("C:4a").ok);
    const auto cap = syntax::capacity();
    s.require("the capacity of an atom is its valence, the weight of a bond its order",
              cap.of_vertex("S:6") == 6 && cap.of_vertex("O-:1") == 1 && cap.of_edge("2") == 2 && cap.of_edge("") == 0);
  }

  {
    const auto ethanol = syntax::read("CCO");
    const auto ce = syntaxis::stacked::census(ethanol.reading.word);
    const auto benzene = syntax::read("c1ccccc1");
    const auto cb = syntaxis::stacked::census(benzene.reading.word);
    bool carbons = benzene.ok;
    for (const auto& v : benzene.reading.word.vertex) carbons = carbons && v == "C:4";
    s.require("ethanol is cones over vertices; benzene a fan: one cone over a vertex, four over edges, three virtual edges",
              ethanol.ok && ce.letters[1] == 2 && ce.letters[2] == 0 && ce.virtual_edges == 0 && carbons && cb.letters[1] == 1 && cb.letters[2] == 4 &&
                  cb.letters[3] == 0 && cb.virtual_edges == 3 && cb.cycles() == 1,
              std::to_string(cb.letters[1]) + ", " + std::to_string(cb.letters[2]) + ", " + std::to_string(cb.virtual_edges));
    const auto cubane = syntax::read("C12C3C4C1C5C2C3C45");
    const auto adamantane = syntax::read("C1C2CC3CC1CC(C2)C3");
    const auto ca = syntaxis::stacked::census(adamantane.reading.word);
    s.require("cubane has no connected order within bases of three and is refused; adamantane needs tetrahedra, and its three cycles are counted",
              !cubane.ok && !cubane.reading.undecided && adamantane.ok && syntaxis::stacked::width(adamantane.reading.word) == 3 && ca.letters[3] > 0 &&
                  ca.cycles() == 3,
              cubane.why + "; adamantane: " + (adamantane.ok ? std::to_string(ca.letters[3]) + " tetrahedra" : adamantane.why));
    const auto salt = syntax::read("[Na+].[Cl-]");
    syntaxis::stacked::Word overloaded;
    overloaded.vertex = {"C:4", "F:1", "F:1", "F:1", "F:1", "F:1"};
    overloaded.cone.resize(6);
    for (std::size_t i = 1; i < 6; i++) overloaded.cone[i] = {{0}, {"1"}};
    syntaxis::stacked::Word methanol;
    methanol.vertex = {"C:4", "O:2"};
    methanol.cone = {{}, {{0}, {"1"}}};
    const auto m = syntax::molecule(methanol);
    s.require("two parts are refused; five bonds on a carbon spell no molecule; C:4 and O:2 joined once is methanol",
              !salt.ok && !syntax::molecule(overloaded).ok && m.ok && graphs::formula(m.molecule) == "CH4O" && graphs::smiles(m.molecule) == "CO",
              salt.why + "; " + graphs::smiles(m.molecule));
  }

  std::vector<syntaxis::stacked::Word> words;
  {
    std::ifstream in(std::string(MOLECULAR_SCIENCE_DOMAIN) + "/graphs/tests/fixtures/rdkit.tsv");
    std::string line, first_wrong;
    std::getline(in, line);
    std::size_t molecules = 0, read = 0, spelt = 0, cycles = 0, alike = 0;
    while (std::getline(in, line)) {
      const auto cell = split(line);
      if (cell.size() < 9 || cell[0].find('.') != std::string::npos) continue;
      molecules++;
      const auto r = syntax::read(cell[0]);
      if (!r.ok) {
        if (first_wrong.empty()) first_wrong = cell[0] + ": " + r.why;
        continue;
      }
      read++;
      words.push_back(r.reading.word);
      const auto back = syntax::molecule(r.reading.word);
      const bool same = back.ok && graphs::key(back.molecule) == graphs::key(r.molecule) && hydrogens(back.molecule) == hydrogens(r.molecule);
      spelt += same;
      if (!same && first_wrong.empty()) first_wrong = cell[0] + " is not spelt again";
      const auto c = syntaxis::stacked::census(r.reading.word);
      cycles += c.cycles() + r.molecule.atoms.size() == r.molecule.bonds.size() + 1 && c.detached == 0;
      bool one = true;
      for (std::size_t k = 6; k < 9; k++) {
        const auto v = syntax::read(cell[k]);
        one = one && v.ok && v.reading.word == r.reading.word;
      }
      alike += one;
      if (!one && first_wrong.empty()) first_wrong = cell[0] + " has a writing read as another word";
    }
    s.require("the fixture's molecules of one part all read within bases of three, but cubane", molecules == 1303 && read + 1 == molecules,
              std::to_string(read) + " of " + std::to_string(molecules) + "; " + first_wrong);
    s.require("each word spells its molecule again, with its hydrogens", spelt == read, std::to_string(spelt) + " of " + std::to_string(read) + "; " + first_wrong);
    s.require("cycles = triangles + 2 tetrahedra - virtual edges, and every cone holds a bond", cycles == read, std::to_string(cycles));
    s.require("three other writings of each molecule read as the very same word", alike == read,
              std::to_string(alike) + " of " + std::to_string(read) + "; " + first_wrong);
  }

  {
    using namespace syntaxis::stacked;
    const auto features = syntax::features();
    Grammar told = grammar({{0, parent, parent | span, parent | span | room}, true}, features);
    Grammar free = grammar({{0}, false}, features);
    for (const auto& w : words) {
      const auto e = events(w, features);
      add(told, e), add(free, e);
    }
    fit(told), fit(free);
    calx::random::Stream rng(20261203, 1, 0, 0);
    std::size_t complete = 0, valid = 0, round = 0, free_complete = 0, free_valid = 0;
    std::string lost;
    for (int k = 0; k < 2000; k++) {
      const auto a = sample(told, rng, 80);
      if (a.complete) {
        complete++;
        const auto m = syntax::molecule(a.word);
        valid += m.ok;
        if (m.ok) {
          const auto st = graphs::standard(m.molecule);
          const auto again = graphs::molecule(graphs::smiles(st.molecule));
          const bool same = st.ok && again.ok && graphs::key(graphs::standard(again.molecule).molecule) == graphs::key(st.molecule);
          round += same;
          if (!same && lost.empty()) lost = graphs::smiles(m.molecule) + (st.ok ? " written " + graphs::smiles(st.molecule) : " has no standard form: " + st.why);
        }
      }
      const auto b = sample(free, rng, 80);
      if (b.complete) free_complete++, free_valid += syntax::molecule(b.word).ok;
    }
    s.require("every word drawn from the conditioned grammar spells a molecule", complete > 1500 && valid == complete,
              std::to_string(valid) + " of " + std::to_string(complete));
    s.require("what a drawn word spells is written and read back as itself", round == valid, std::to_string(round) + " of " + std::to_string(valid) + "; " + lost);
    s.require("the context-free grammar overloads atoms in some of its words", free_complete > 1000 && free_valid < free_complete,
              std::to_string(free_valid) + " of " + std::to_string(free_complete));
  }

  return s.done();
}
