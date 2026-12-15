// Checks of molecular_science/graphs: molecules read from SMILES, their Kekulé forms, their key and their text.
//
// - By hand: the formulae and hydrogens of molecules whose reading turns on a rule (pyridine against pyrrole, furan, an aromatic
//   carbon with a double bond out of the ring, pyridinium, a pyridine N-oxide in both its writings, biphenyl with and without its
//   single bond written, isotopes, hydrogens written as atoms).
// - Refusals: every malformed text with its reason, and aromatic rings that have no Kekulé form (cyclopentadienyl without its
//   hydrogen or charge).
// - The key: the two Kekulé forms of benzene, of o-xylene, of naphthalene and of biphenylene are one key and one canonical form;
//   o-, m- and p-xylene, the two cyclohexadienes, and a ketone and its enol are different keys.
// - Held to RDKit (tests/fixtures/rdkit.tsv, made by make_fixtures.py): on 1,305 molecules, a hand list and 600 each from QM9 and
//   ZINC250k, the formula, the atoms, the bonds and the hydrogens are RDKit's; three other writings of each molecule (atoms in a
//   random order, two of them in a Kekulé form) have its key and its canonical text; two molecules share a key exactly when RDKit
//   gives them one canonical SMILES; what is written reads back as the same molecule. (RDKit rewrites a nitrogen of valence five as
//   its charge-separated form; this module keeps what is written, so those two writings are checked by hand above and are not
//   in the fixture.)

#include <molecular_science/graphs/molecule.hpp>
#include <molecular_science/graphs/smiles.hpp>

#include <calx/verification/check.hpp>

#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

using namespace molecular_science::graphs;

namespace {

int hydrogens(const Molecule& M) {
  int h = 0;
  for (const auto& a : M.atoms) h += a.hydrogens + (a.element == 1 ? 1 : 0);
  return h;
}

// The canonical form of a text: its standard Kekulé molecule, key and canonical SMILES; ok false when it does not read.
struct Form {
  bool ok = false;
  std::string why, formula, key, text, code;
  Molecule molecule;
};
Form form(const std::string& smiles_text) {
  Form f;
  const auto m = molecule(smiles_text);
  if (!m.ok) return f.why = m.why, f;
  const auto s = standard(m.molecule);
  if (!s.ok) return f.why = s.why, f;
  f.ok = true;
  f.molecule = s.molecule;
  f.formula = formula(s.molecule);
  f.key = key(s.molecule);
  f.text = smiles(s.molecule);
  f.code = morphe::combinatorics::canonical_labelling(graph(s.molecule)).code;
  return f;
}

std::vector<std::string> split(const std::string& line) {
  std::vector<std::string> out;
  std::stringstream in(line);
  std::string cell;
  while (std::getline(in, cell, '\t')) out.push_back(cell);
  return out;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  {
    const std::vector<std::pair<std::string, std::string>> cases = {
        {"c1ccccc1", "C6H6"},          {"c1ccncc1", "C5H5N"},         {"c1cc[nH]c1", "C4H5N"},        {"c1ccoc1", "C4H4O"},
        {"c1ccsc1", "C4H4S"},          {"O=c1cc[nH]cc1", "C5H5NO"},   {"c1cc[n+](C)cc1", "C6H8N+"},   {"[O-][n+]1ccccc1", "C5H5NO"},
        {"O=n1ccccc1", "C5H5NO"},      {"c1ccccc1c1ccccc1", "C12H10"}, {"c1ccc(cc1)-c1ccccc1", "C12H10"}, {"c1ccc2ccccc2c1", "C10H8"},
        {"c1ccc2cccc-2cc1", "C10H8"},  {"[13CH4]", "CH4"},            {"[2H]O[2H]", "H2O"},           {"[H]C([H])([H])[H]", "CH4"},
        {"[H][H]", "H2"},              {"C[N+](=O)[O-]", "CH3NO2"},   {"CN(=O)=O", "CH3NO2"},         {"OS(=O)(=O)O", "H2O4S"},
        {"OP(=O)(O)O", "H3O4P"},       {"[NH4+]", "H4N+"},            {"CC(=O)[O-]", "C2H3O2-"},      {"[Na+].[Cl-]", "ClNa"},
        {"C1%10CCCCC1CCCC%10", "C10H18"}, {"Cn1cnc2c1c(=O)n(C)c(=O)n2C", "C8H10N4O2"}, {"[cH-]1cccc1", "C5H5-"}, {"c1ccc[cH+]cc1", "C7H7+"},
        {"c1cc2cc3ccc(cc4ccc(cc5ccc(cc1n2)[nH]5)n4)[nH]3", "C20H14N4"}};
    std::string wrong;
    for (const auto& [text, expected] : cases) {
      const auto f = form(text);
      if (!f.ok || f.formula != expected) wrong += " " + text + " gave " + (f.ok ? f.formula : f.why) + ";";
    }
    s.require("formulae by hand: aromatic nitrogens of both kinds, charges, isotopes, written hydrogens, ring numbers with %", wrong.empty(), wrong);
  }

  {
    const std::vector<std::string> malformed = {"",        "C(",      "C)",     "C1CC",   "C==C", "=C",        "C[",     "[Xx]",    "C$C",
                                                "C1CC1C1", "C11",     "[*]",    "C.",     "Cx",   "C%1CC%1",   "cC",     "c1ccccc1c", "C(=)C",
                                                "C12CC12", "[C@@",    "Si"};
    std::string read;
    for (const auto& text : malformed) {
      const auto m = molecule(text);
      if (m.ok || m.why.empty()) read += " '" + text + "'";
    }
    // "C1CC1C1" leaves ring 1 open; "C12CC12" joins one pair twice; "cC" and "c1ccccc1c" hold an aromatic atom on no ring.
    s.require("malformed texts are refused, each with its reason", read.empty(), read);
    const std::vector<std::string> open_shell = {"c1cccc1", "c1cc1", "c1cccn1", "c1ccccc1c1cccc1"};
    std::string kept;
    for (const auto& text : open_shell) {
      const auto f = form(text);
      if (f.ok) kept += " " + text + " as " + f.text;
    }
    s.require("aromatic rings with no Kekule form are refused", kept.empty(), kept);
  }

  {
    const std::vector<std::vector<std::string>> same = {
        {"c1ccccc1", "C1=CC=CC=C1", "C=1C=CC=CC1", "C1C=CC=CC=1"},
        {"Cc1ccccc1C", "CC1=C(C)C=CC=C1", "CC1=CC=CC=C1C"},
        {"c1ccc2ccccc2c1", "C1=CC=C2C=CC=CC2=C1", "C1=CC2=CC=CC=C2C=C1"},
        {"c1ccc2c(c1)-c1ccccc1-2", "C1=CC2=C3C=CC=CC3=C2C=C1", "C1=CC=C2C(=C1)C1=CC=CC=C21"},
        {"C1=CC=CC=CC=C1", "C=1C=CC=CC=CC1"},
        {"O=c1cc[nH]cc1", "O=C1C=CNC=C1"}};
    std::string wrong;
    for (const auto& group : same) {
      const auto first = form(group[0]);
      for (const auto& text : group) {
        const auto f = form(text);
        if (!f.ok || f.key != first.key || f.code != first.code || f.text != first.text) wrong += " " + text + " (" + (f.ok ? f.text : f.why) + ")";
      }
    }
    s.require("Kekule forms of one molecule have one key, one canonical form and one text", wrong.empty(), wrong);
    const std::vector<std::string> different = {"Cc1ccccc1C", "Cc1cccc(C)c1", "Cc1ccc(C)cc1", "C1=CCCC=C1", "C1=CCC=CC1", "O=C1CCCCC1", "OC1=CCCCC1",
                                                "c1ccncc1",   "c1cc[nH]c1",   "C[N+](=O)[O-]", "CN(=O)=O",  "[13CH4]",    "C",          "c1ccc2ncccc2c1",
                                                "c1ccc2cnccc2c1"};
    std::set<std::string> keys;
    for (const auto& text : different) keys.insert(form(text).key);
    s.require("isomers, tautomers, charge-separated forms and isotopes have keys of their own", keys.size() == different.size(),
              std::to_string(keys.size()) + " keys of " + std::to_string(different.size()));
  }

  {
    std::ifstream in(std::string(MOLECULAR_SCIENCE_FIXTURES) + "/rdkit.tsv");
    std::string line;
    std::getline(in, line);
    std::size_t molecules = 0, counts = 0, variants = 0, round = 0;
    std::string first_wrong;
    std::map<std::string, std::string> class_of_key, key_of_class;
    std::size_t split_classes = 0, merged_classes = 0;
    while (std::getline(in, line)) {
      const auto cell = split(line);
      if (cell.size() < 9) continue;
      molecules++;
      const auto f = form(cell[0]);
      const bool right = f.ok && f.formula == cell[1] && std::to_string(f.molecule.atoms.size()) == cell[2] &&
                         std::to_string(f.molecule.bonds.size()) == cell[3] && std::to_string(hydrogens(f.molecule)) == cell[4];
      if (!right && first_wrong.empty()) first_wrong = cell[0] + " gave " + (f.ok ? f.formula : f.why) + " for " + cell[1];
      counts += right;
      if (!f.ok) continue;
      bool alike = true;
      for (std::size_t k = 6; k < 9; k++) {
        const auto v = form(cell[k]);
        alike = alike && v.ok && v.key == f.key && v.text == f.text && v.code == f.code;
        if (!(v.ok && v.key == f.key && v.text == f.text) && first_wrong.empty()) first_wrong = cell[k] + " is not read as " + cell[0];
      }
      variants += alike;
      const auto back = form(f.text);
      round += back.ok && back.key == f.key && back.code == f.code && back.text == f.text;
      const auto [k, fresh_key] = class_of_key.insert({f.key, cell[5]});
      if (!fresh_key && k->second != cell[5]) merged_classes++;
      const auto [c, fresh_class] = key_of_class.insert({cell[5], f.key});
      if (!fresh_class && c->second != f.key) split_classes++;
    }
    s.require("the fixture was read", molecules == 1305, std::to_string(molecules) + " molecules");
    s.require("held to RDKit on 1,305 molecules: formula, atoms, bonds and hydrogens", counts == molecules,
              std::to_string(counts) + " of " + std::to_string(molecules) + "; " + first_wrong);
    s.require("three other writings of each molecule have its key, its canonical form and its text", variants == molecules,
              std::to_string(variants) + " of " + std::to_string(molecules) + "; " + first_wrong);
    s.require("two molecules share a key exactly when RDKit gives them one canonical SMILES", merged_classes == 0 && split_classes == 0,
              std::to_string(merged_classes) + " keys over two classes, " + std::to_string(split_classes) + " classes over two keys");
    s.require("what is written reads back as the same molecule", round == molecules, std::to_string(round) + " of " + std::to_string(molecules));
  }

  return s.done();
}
