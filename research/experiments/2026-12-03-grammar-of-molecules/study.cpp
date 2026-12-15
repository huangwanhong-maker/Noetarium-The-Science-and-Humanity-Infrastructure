// The study of molecules as words of simplices (README.md): the corpora read, counted, learned from, sampled and compared.
//
//   study read <corpus.tsv> <column of SMILES> <column of parts or -> <out.words>
//   study census <a.words> ...
//   study ladder --train <words:part> [--limit n] --test <name>=<words:part> ...
//   study sample --train <words:part> [--limit n] --n <samples> --seed <s> --out <prefix>
//   study grammar --train <words:part> --out <productions.tsv>      the context-free grammar by relative frequency
//   study derive <SMILES> ...                                       canonical derivations, event by event, with every context
//   study map <corpus.tsv> <column of SMILES> <out.tsv>             each molecule's word and the atom of the input each vertex is
//
// Every result is written to standard output as JSON; progress goes to standard error.

#include "common.hpp"

#include <calx/random/stream.hpp>

#include <chrono>
#include <cmath>
#include <map>
#include <set>
#include <unordered_set>

using namespace study;
namespace ms = molecular_science;
namespace st = syntaxis::stacked;
namespace mc = morphe::combinatorics;

namespace {

double seconds() {
  static const auto start = std::chrono::steady_clock::now();
  return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

// ---------------------------------------------------------------------------------------------------------------- read

int read(int argc, char** argv) {
  if (argc < 6) return std::cerr << "study read <corpus.tsv> <smiles column> <part column or -> <out.words>\n", 2;
  std::ifstream in(argv[2]);
  std::string line;
  std::getline(in, line);
  const auto header = split(line);
  std::size_t smiles_at = header.size(), part_at = header.size();
  for (std::size_t i = 0; i < header.size(); i++) {
    if (header[i] == argv[3]) smiles_at = i;
    if (header[i] == argv[4]) part_at = i;
  }
  if (smiles_at == header.size()) return std::cerr << "no column " << argv[3] << "\n", 2;
  std::vector<std::string> lines;
  while (std::getline(in, line)) lines.push_back(line);
  struct Row {
    std::string id, part, status, text;
    std::size_t atoms = 0, bonds = 0, treewidth = 0, greedy = 0;
    std::uint64_t key = 0;
    bool canonical = true;
  };
  std::vector<Row> rows(lines.size());
  parallel(lines.size(), [&](unsigned, std::size_t i) {
    const auto cell = split(lines[i]);
    Row& r = rows[i];
    r.id = cell[0];
    if (part_at < cell.size()) r.part = cell[part_at];
    const auto m = ms::graphs::molecule(cell[smiles_at]);
    if (!m.ok) return void(r.status = "unread");
    const auto s = ms::graphs::standard(m.molecule);
    if (!s.ok) return void(r.status = "no Kekule form");
    r.atoms = s.molecule.atoms.size(), r.bonds = s.molecule.bonds.size();
    for (auto p : ms::graphs::components(s.molecule))
      if (p != 0) return void(r.status = "parts");
    r.key = fnv(ms::graphs::key(s.molecule));
    std::vector<std::array<std::size_t, 2>> edges;
    for (const auto& b : s.molecule.bonds) edges.push_back({b.a, b.b});
    // The treewidth: the minimum-degree order is exact to 3; above it, the search decides each width in turn.
    r.treewidth = mc::eliminate(r.atoms, edges, {}, false).width;
    if (r.treewidth > 3) {
      std::size_t k = 3;
      while (true) {
        const auto found = mc::eliminate_within(r.atoms, edges, k, {}, false);
        if (found.found || !found.decided) break;
        k++;
      }
      r.treewidth = k;
    }
    const auto reading = st::read(ms::graphs::graph(s.molecule));
    r.greedy = reading.width, r.canonical = reading.canonical;
    if (!reading.ok) return void(r.status = reading.undecided ? "undecided" : "no connected order");
    r.status = "ok";
    r.text = written(reading.word);
  });
  std::unordered_set<std::uint64_t> seen;
  std::ofstream out(argv[5]);
  out << "# id\tpart\tatoms\tbonds\tkey\ttreewidth\tgreedy connected width\tcanonical\tstatus\tword\n";
  char key[32];
  for (auto& r : rows) {
    if (r.status == "ok" || r.status == "no connected order" || r.status == "undecided") {
      if (!seen.insert(r.key).second) r.status = "duplicate";
    }
    if (part_at == header.size()) r.part = r.key % 10 == 0 ? "test" : "train";
    std::snprintf(key, sizeof key, "%016llx", static_cast<unsigned long long>(r.key));
    out << r.id << '\t' << r.part << '\t' << r.atoms << '\t' << r.bonds << '\t' << key << '\t' << r.treewidth << '\t' << r.greedy << '\t' << r.canonical << '\t'
        << r.status << '\t' << r.text << '\n';
  }
  std::cerr << rows.size() << " molecules in " << seconds() << " s\n";
  return 0;
}

// -------------------------------------------------------------------------------------------------------------- census

int census(int argc, char** argv) {
  std::cout << "{";
  for (int a = 2; a < argc; a++) {
    std::ifstream in(argv[a]);
    std::string line;
    std::map<std::string, std::size_t> status, part;
    std::map<std::size_t, std::size_t> treewidth, greedy, atoms, cycles;
    std::size_t molecules = 0, inexact = 0, read = 0;
    std::size_t letters[4] = {0, 0, 0, 0}, virtual_edges = 0, vertices = 0, bonds = 0, with_tetrahedron = 0, with_virtual = 0;
    std::set<std::string> labels, letter_texts, faces;
    while (std::getline(in, line)) {
      if (line.empty() || line[0] == '#') continue;
      const Entry e = entry(line);
      molecules++, status[e.status]++;
      if (e.status == "unread" || e.status == "no Kekule form" || e.status == "parts" || e.status == "duplicate") continue;
      treewidth[e.treewidth]++, greedy[e.greedy]++;
      if (e.status != "ok") continue;
      read++, part[e.part]++, atoms[e.atoms]++, inexact += !e.canonical;
      const Word W = word(e.text);
      const auto c = st::census(W);
      cycles[static_cast<std::size_t>(c.cycles())]++;
      for (int d = 1; d <= 3; d++) letters[d] += c.letters[d];
      virtual_edges += c.virtual_edges, vertices += c.vertices, bonds += c.edges, with_tetrahedron += c.letters[3] > 0, with_virtual += c.virtual_edges > 0;
      for (const auto& v : W.vertex) labels.insert(v);
      for (std::size_t i = 1; i < W.cone.size(); i++) letter_texts.insert(st::text(st::Letter{W.vertex[i], W.cone[i].edge}));
    }
    const auto table = [](const std::map<std::size_t, std::size_t>& m) {
      std::string s = "{";
      for (const auto& [k, v] : m) s += (s.size() > 1 ? ", " : "") + quoted(std::to_string(k)) + ": " + std::to_string(v);
      return s + "}";
    };
    std::string name = argv[a];
    name = name.substr(name.find_last_of('/') + 1);
    name = name.substr(0, name.find('.'));
    std::cout << (a > 2 ? ",\n " : "\n ") << quoted(name) << ": {\"molecules\": " << molecules << ", \"status\": {";
    bool first = true;
    for (const auto& [k, v] : status) std::cout << (first ? "" : ", ") << quoted(k) << ": " << v, first = false;
    std::cout << "}, \"parts\": {";
    first = true;
    for (const auto& [k, v] : part) std::cout << (first ? "" : ", ") << quoted(k) << ": " << v, first = false;
    std::cout << "},\n  \"treewidth\": " << table(treewidth) << ", \"greedy_connected_width\": " << table(greedy) << ",\n  \"read\": " << read
              << ", \"canonical_search_cut_short\": " << inexact << ", \"atoms\": " << vertices << ", \"bonds\": " << bonds << ", \"cones_over_vertices\": "
              << letters[1] << ", \"triangles\": " << letters[2] << ", \"tetrahedra\": " << letters[3] << ", \"virtual_edges\": " << virtual_edges
              << ", \"molecules_with_a_tetrahedron\": " << with_tetrahedron << ", \"molecules_with_a_virtual_edge\": " << with_virtual
              << ",\n  \"atom_labels\": " << labels.size() << ", \"letters\": " << letter_texts.size() << ",\n  \"atoms_per_molecule\": " << table(atoms)
              << ",\n  \"cycles_per_molecule\": " << table(cycles) << "}";
  }
  std::cout << "\n}\n";
  return 0;
}

// -------------------------------------------------------------------------------------------------------------- ladder

struct Rung {
  std::string name, about;
  st::Spec spec;
};
std::vector<Rung> rungs() {
  using namespace st;
  return {{"face", "context-free: the face and how many cones it carries", {{0}, false}},
          {"parent", "context-free, refined: and the letter that opened the face", {{0, parent}, false}},
          {"span", "and the distance between the ends of the face's edges", {{0, parent, parent | span}, false}},
          {"room", "and the room its atoms have left (no span)", {{0, parent, parent | room}, false}},
          {"span+room", "span and room", {{0, parent, parent | span, parent | span | room}, false}},
          {"span+room, fits", "span and room, a letter that does not fit given no probability", {{0, parent, parent | span, parent | span | room}, true}},
          {"span+room+size", "and how many atoms the molecule has so far",
           {{0, parent, parent | span, parent | span | room, parent | span | room | st::size}, false}},
          {"span+room+size, fits", "the same, a letter that does not fit given no probability",
           {{0, parent, parent | span, parent | span | room, parent | span | room | st::size}, true}}};
}

struct Options {
  std::map<std::string, std::vector<std::string>> many;
  std::string one(const std::string& k, const std::string& otherwise = "") const {
    const auto it = many.find(k);
    return it == many.end() || it->second.empty() ? otherwise : it->second.back();
  }
};
Options options(int argc, char** argv) {
  Options o;
  for (int a = 2; a + 1 < argc; a += 2) o.many[argv[a]].push_back(argv[a + 1]);
  return o;
}

// The grammars of every rung, learned from a part of a file of readings; the keys of what they learned from.
struct Learned {
  std::vector<Rung> rung;
  std::vector<st::Grammar> grammar;
  std::unordered_set<std::uint64_t> keys;
  std::size_t words = 0, atoms = 0;
};
Learned learn(const Source& from, std::size_t limit, const std::vector<std::string>& only = {}) {
  Learned L;
  const auto features = ms::syntax::features();
  for (const auto& r : rungs()) {
    if (!only.empty() && std::find(only.begin(), only.end(), r.name) == only.end()) continue;
    L.rung.push_back(r), L.grammar.push_back(st::grammar(r.spec, features));
  }
  std::vector<std::vector<st::Event>> batch;
  const auto flush = [&] {
    std::vector<std::thread> threads;
    for (std::size_t g = 0; g < L.grammar.size(); g++)
      threads.emplace_back([&, g] {
        for (const auto& e : batch) st::add(L.grammar[g], e);
      });
    for (auto& t : threads) t.join();
    batch.clear();
  };
  L.words = stream<std::vector<st::Event>>(
      from, limit, [&](unsigned, const Entry& e) { return st::events(word(e.text), features); },
      [&](const Entry& e, std::vector<st::Event>& events) {
        L.keys.insert(e.key), L.atoms += e.atoms;
        batch.push_back(std::move(events));
        if (batch.size() >= 8192) flush();
      });
  flush();
  std::cerr << "learned from " << L.words << " words in " << seconds() << " s\n";
  std::vector<std::thread> threads;
  for (std::size_t g = 0; g < L.grammar.size(); g++) threads.emplace_back([&, g] { st::fit(L.grammar[g]); });
  for (auto& t : threads) t.join();
  std::cerr << "fitted in " << seconds() << " s\n";
  return L;
}

std::string described(const Learned& L, std::size_t g) {
  const auto& G = L.grammar[g];
  std::string s = "{\"name\": " + quoted(L.rung[g].name) + ", \"about\": " + quoted(L.rung[g].about) + ", \"conditioned\": " + (G.spec.conditioned ? "true" : "false") +
                  ", \"outcomes\": " + std::to_string(G.outcome.size()) + ", \"productions\": " + std::to_string(G.rule.size()) + ", \"faces\": " +
                  std::to_string(G.arity_of_face.size()) + ", \"events\": " + std::to_string(G.events) + ", \"contexts\": [";
  for (std::size_t l = 0; l < G.level.size(); l++) s += (l ? ", " : "") + std::to_string(G.level[l].n.size());
  s += "], \"alpha\": [";
  for (std::size_t l = 0; l < G.level.size(); l++) s += (l ? ", " : "") + num(G.level[l].alpha);
  return s + "]}";
}

int ladder(int argc, char** argv) {
  const Options o = options(argc, argv);
  const std::size_t limit = std::stoul(o.one("--limit", "0"));
  const Learned L = learn(source(o.one("--train")), limit);
  const auto features = ms::syntax::features();
  std::cout << "{\"train\": " << quoted(o.one("--train")) << ", \"words\": " << L.words << ", \"atoms\": " << L.atoms << ",\n \"grammars\": [";
  for (std::size_t g = 0; g < L.grammar.size(); g++) std::cout << (g ? ",\n   " : "\n   ") << described(L, g);
  std::cout << "],\n \"tests\": {";
  const auto it = o.many.find("--test");
  bool first_test = true;
  for (const auto& spec : it == o.many.end() ? std::vector<std::string>{} : it->second) {
    const auto eq = spec.find('=');
    const std::string name = spec.substr(0, eq);
    struct Score {
      std::vector<double> bits;
      std::vector<char> novel, unruled;
    };
    const std::size_t G = L.grammar.size();
    std::vector<std::vector<st::Scratch>> scratch(cores(), std::vector<st::Scratch>(G));
    std::vector<double> sum(G, 0), squares(G, 0);
    std::vector<std::size_t> novel(G, 0), unruled(G, 0);
    std::size_t atoms = 0, events = 0, known = 0;
    const std::size_t words = stream<Score>(
        source(spec.substr(eq + 1)), std::stoul(o.one("--test-limit", "0")),
        [&](unsigned t, const Entry& e) {
          const auto ev = st::events(word(e.text), features);
          Score s;
          for (std::size_t g = 0; g < G; g++) {
            const auto b = st::bits(L.grammar[g], ev, &scratch[t][g]);
            s.bits.push_back(b.bits), s.novel.push_back(b.novel > 0), s.unruled.push_back(b.unruled > 0);
          }
          s.bits.push_back(static_cast<double>(ev.size()));
          return s;
        },
        [&](const Entry& e, Score& s) {
          atoms += e.atoms, events += static_cast<std::size_t>(s.bits.back()), known += L.keys.count(e.key);
          for (std::size_t g = 0; g < G; g++) sum[g] += s.bits[g], squares[g] += s.bits[g] * s.bits[g], novel[g] += s.novel[g], unruled[g] += s.unruled[g];
        });
    std::cout << (first_test ? "\n  " : ",\n  ") << quoted(name) << ": {\"source\": " << quoted(spec.substr(eq + 1)) << ", \"words\": " << words << ", \"atoms\": " << atoms
              << ", \"events\": " << events << ", \"in_training\": " << known << ", \"grammars\": {";
    for (std::size_t g = 0; g < G; g++) {
      const double mean = sum[g] / static_cast<double>(words), sd = std::sqrt(std::max(0.0, squares[g] / static_cast<double>(words) - mean * mean));
      std::cout << (g ? ",\n    " : "\n    ") << quoted(L.rung[g].name) << ": {\"bits_per_molecule\": " << num(mean) << ", \"sd\": " << num(sd)
                << ", \"bits_per_atom\": " << num(sum[g] / static_cast<double>(atoms)) << ", \"with_an_unseen_letter\": " << novel[g]
                << ", \"with_an_unseen_production\": " << unruled[g] << "}";
    }
    std::cout << "}}";
    first_test = false;
    std::cerr << name << " scored in " << seconds() << " s\n";
  }
  std::cout << "}}\n";
  return 0;
}

// -------------------------------------------------------------------------------------------------------------- sample

int sample(int argc, char** argv) {
  const Options o = options(argc, argv);
  const std::size_t limit = std::stoul(o.one("--limit", "0")), n = std::stoul(o.one("--n", "30000")), cap = std::stoul(o.one("--cap", "200"));
  const std::uint64_t seed = std::stoull(o.one("--seed", "20261203"));
  const Learned L = learn(source(o.one("--train")), limit, {"face", "parent", "span", "span+room", "span+room, fits", "span+room+size, fits"});
  std::cout << "{\"train\": " << quoted(o.one("--train")) << ", \"words\": " << L.words << ", \"samples\": " << n << ", \"seed\": " << seed << ", \"cap\": " << cap
            << ",\n \"grammars\": {";
  for (std::size_t g = 0; g < L.grammar.size(); g++) {
    struct Drawn {
      bool complete = false, valid = false, canonical = false;
      std::uint64_t key = 0;
      std::size_t atoms = 0;
      double bits = 0;
      std::string smiles;
    };
    std::vector<Drawn> drawn(n);
    parallel(n, [&](unsigned, std::size_t i) {
      calx::random::Stream rng(seed, g, i, 0);
      const auto s = st::sample(L.grammar[g], rng, cap);
      Drawn& d = drawn[i];
      d.complete = s.complete, d.bits = s.bits;
      if (!s.complete) return;
      const auto m = ms::syntax::molecule(s.word);
      if (!m.ok) return;
      const auto standard = ms::graphs::standard(m.molecule);
      if (!standard.ok) return;
      d.valid = true, d.atoms = standard.molecule.atoms.size();
      d.key = fnv(ms::graphs::key(standard.molecule));
      d.smiles = ms::graphs::smiles(standard.molecule);
      const auto again = st::read(ms::graphs::graph(standard.molecule));
      d.canonical = again.ok && again.word == s.word;
    });
    std::size_t complete = 0, valid = 0, canonical = 0, novel = 0, atoms = 0;
    double bits = 0;
    std::unordered_set<std::uint64_t> unique, unique_novel;
    std::ofstream out(o.one("--out") + "-" + std::to_string(g) + ".smi");
    out << "# " << L.rung[g].name << "\n";
    for (const auto& d : drawn) {
      complete += d.complete;
      if (!d.valid) {
        out << (d.complete ? "!\n" : "?\n");  // ! a word that spells no molecule; ? a word not finished within the cap
        continue;
      }
      valid++, canonical += d.canonical, atoms += d.atoms, bits += d.bits;
      unique.insert(d.key);
      if (!L.keys.count(d.key)) novel++, unique_novel.insert(d.key);
      out << d.smiles << "\n";
    }
    std::cout << (g ? ",\n  " : "\n  ") << quoted(L.rung[g].name) << ": {\"complete\": " << complete << ", \"valid\": " << valid << ", \"unique\": " << unique.size()
              << ", \"novel\": " << novel << ", \"unique_and_novel\": " << unique_novel.size() << ", \"canonical\": " << canonical << ", \"mean_atoms\": "
              << num(valid ? static_cast<double>(atoms) / static_cast<double>(valid) : 0) << ", \"mean_bits_of_valid\": "
              << num(valid ? bits / static_cast<double>(valid) : 0) << ", \"file\": " << quoted(o.one("--out") + "-" + std::to_string(g) + ".smi") << "}";
    std::cerr << L.rung[g].name << " sampled in " << seconds() << " s\n";
  }
  std::cout << "}}\n";
  return 0;
}

// ------------------------------------------------------------------------------------------------------------- grammar

// The context-free grammar by relative frequency, as its productions: for each nonterminal (a face and the cones it already
// carries, counted to two) every outcome seen there (a letter, or "." for closing the face), with its count and its relative
// frequency, and the faces the letter opens. The summary counts the alphabet by dimension, the nonterminals by arity and the
// productions. Nothing is smoothed: this is the grammar as the training words write it.
int grammar(int argc, char** argv) {
  const Options o = options(argc, argv);
  const auto features = ms::syntax::features();
  struct Cell {
    double n = 0;
    std::vector<std::string> makes;
  };
  std::map<std::pair<std::string, std::size_t>, std::map<std::string, Cell>> table;  // (face, count) ↦ outcome ↦ cell
  std::map<std::string, std::size_t> arity_of_face;
  std::size_t words = 0;
  std::vector<std::vector<st::Event>> batch;
  const auto flush = [&] {
    for (const auto& ev : batch)
      for (const auto& e : ev) {
        auto& c = table[{e.context.face, e.context.count}][e.outcome];
        c.n += 1;
        if (c.makes.empty()) c.makes = e.makes;
        arity_of_face[e.context.face] = e.context.arity;
      }
    batch.clear();
  };
  words = stream<std::vector<st::Event>>(
      source(o.one("--train")), std::stoul(o.one("--limit", "0")), [&](unsigned, const Entry& e) { return st::events(word(e.text), features); },
      [&](const Entry&, std::vector<st::Event>& ev) {
        batch.push_back(std::move(ev));
        if (batch.size() >= 8192) flush();
      });
  flush();
  std::ofstream out(o.one("--out"));
  out << "# arity\tface\tcount\toutcome\tevents\tevents at the nonterminal\trelative frequency\tfaces opened\n";
  std::set<std::string> letters[4], roots, productions;
  std::size_t faces_by_arity[4] = {0, 0, 0, 0}, nonterminals = 0, rules = 0;
  for (const auto& [face, a] : arity_of_face) faces_by_arity[std::min<std::size_t>(a, 3)]++;
  for (const auto& [context, outcomes] : table) {
    double total = 0;
    for (const auto& [_, c] : outcomes) total += c.n;
    const std::size_t a = arity_of_face[context.first];
    nonterminals++;
    for (const auto& [outcome, c] : outcomes) {
      rules++;
      if (a == 0) roots.insert(outcome);
      else if (outcome != ".") letters[a].insert(outcome), productions.insert(context.first + ">" + outcome);
      std::string makes;
      for (const auto& m : c.makes) makes += (makes.empty() ? "" : " ") + m;
      out << a << '\t' << (context.first.empty() ? "^" : context.first) << '\t' << context.second << '\t' << outcome << '\t' << static_cast<long long>(c.n) << '\t'
          << static_cast<long long>(total) << '\t' << num(c.n / total) << '\t' << makes << '\n';
    }
  }
  std::set<std::string> all;
  for (int d = 1; d <= 3; d++) all.insert(letters[d].begin(), letters[d].end());
  std::cout << "{\"train\": " << quoted(o.one("--train")) << ", \"words\": " << words << ", \"root_labels\": " << roots.size() << ", \"letters\": {\"1\": "
            << letters[1].size() << ", \"2\": " << letters[2].size() << ", \"3\": " << letters[3].size() << ", \"distinct\": " << all.size()
            << "}, \"faces\": {\"1\": " << faces_by_arity[1] << ", \"2\": " << faces_by_arity[2] << ", \"3\": " << faces_by_arity[3]
            << "}, \"nonterminals\": " << nonterminals - 1 << ", \"productions\": " << productions.size() << ", \"rules\": " << rules << "}\n";
  return 0;
}

// -------------------------------------------------------------------------------------------------------------- derive

// The canonical derivation of each molecule given, event by event: the nonterminal in front with every context a level of the
// ladder reads, the outcome, and the faces it opens; and the word with the atom of the input each vertex is (atoms in the order
// the SMILES writes them, hydrogens written as atoms folded away).
int derive(int argc, char** argv) {
  const auto features = ms::syntax::features();
  std::cout << "[";
  for (int a = 2; a < argc; a++) {
    const auto m = ms::graphs::molecule(argv[a]);
    const auto s = m.ok ? ms::graphs::standard(m.molecule) : ms::graphs::Result{};
    const auto reading = s.ok ? st::read(ms::graphs::graph(s.molecule)) : st::Reading{};
    std::cout << (a > 2 ? ",\n " : "\n ") << "{\"smiles\": " << quoted(argv[a]) << ", \"ok\": " << (reading.ok ? "true" : "false");
    if (reading.ok) {
      std::cout << ", \"word\": " << quoted(written(reading.word)) << ", \"atom\": [";
      for (std::size_t i = 0; i < reading.vertex.size(); i++) std::cout << (i ? ", " : "") << reading.vertex[i];
      std::cout << "], \"events\": [";
      const auto ev = st::events(reading.word, features);
      for (std::size_t i = 0; i < ev.size(); i++) {
        const auto& e = ev[i];
        std::string makes;
        for (const auto& f : e.makes) makes += (makes.empty() ? "" : ", ") + quoted(f);
        std::cout << (i ? ",\n   " : "\n   ") << "{\"arity\": " << e.context.arity << ", \"face\": " << quoted(e.context.face) << ", \"count\": " << e.context.count
                  << ", \"parent\": " << quoted(e.context.parent) << ", \"span\": " << quoted(e.context.span) << ", \"room\": " << quoted(e.context.room)
                  << ", \"size\": " << e.context.size << ", \"outcome\": " << quoted(e.outcome) << ", \"makes\": [" << makes << "]}";
      }
      std::cout << "]";
    } else {
      std::cout << ", \"why\": " << quoted(!m.ok ? "unread" : !s.ok ? s.why : reading.why);
    }
    std::cout << "}";
  }
  std::cout << "\n]\n";
  return 0;
}

// ----------------------------------------------------------------------------------------------------------------- map

// For every molecule of a corpus: its canonical word and, for each vertex of the word, the atom of the input it is (atoms in the
// order the SMILES writes them, hydrogens written as atoms folded away). Grammars that read more than the constitution (oriented
// letters) start from this map.
int map(int argc, char** argv) {
  if (argc < 5) return std::cerr << "study map <corpus.tsv> <smiles column> <out.tsv>\n", 2;
  std::ifstream in(argv[2]);
  std::string line;
  std::getline(in, line);
  const auto header = split(line);
  std::size_t at = header.size();
  for (std::size_t i = 0; i < header.size(); i++)
    if (header[i] == argv[3]) at = i;
  if (at == header.size()) return std::cerr << "no column " << argv[3] << "\n", 2;
  std::vector<std::string> lines;
  while (std::getline(in, line)) lines.push_back(line);
  std::vector<std::string> rows(lines.size());
  parallel(lines.size(), [&](unsigned, std::size_t i) {
    const auto cell = split(lines[i]);
    const std::string smiles = at < cell.size() ? cell[at] : "";
    const auto m = ms::graphs::molecule(smiles);
    const auto s = m.ok ? ms::graphs::standard(m.molecule) : ms::graphs::Result{};
    std::string status = "unread", text, atoms;
    if (m.ok && !s.ok) status = "no Kekule form";
    if (s.ok) {
      bool whole = true;
      for (auto p : ms::graphs::components(s.molecule)) whole = whole && p == 0;
      if (!whole) status = "parts";
      else {
        const auto reading = st::read(ms::graphs::graph(s.molecule));
        if (!reading.ok) status = "refused";
        else {
          status = "ok", text = written(reading.word);
          for (std::size_t k = 0; k < reading.vertex.size(); k++) atoms += (k ? " " : "") + std::to_string(reading.vertex[k]);
        }
      }
    }
    rows[i] = cell[0] + '\t' + smiles + '\t' + status + '\t' + text + '\t' + atoms;
  });
  std::ofstream out(argv[4]);
  out << "# id\tsmiles\tstatus\tword\tatom of each vertex\n";
  for (const auto& r : rows) out << r << '\n';
  std::cerr << rows.size() << " molecules mapped in " << seconds() << " s\n";
  return 0;
}

}  // namespace

int semantics(int argc, char** argv);

int main(int argc, char** argv) {
  const std::string command = argc > 1 ? argv[1] : "";
  seconds();
  if (command == "read") return read(argc, argv);
  if (command == "census") return census(argc, argv);
  if (command == "ladder") return ladder(argc, argv);
  if (command == "sample") return sample(argc, argv);
  if (command == "semantics") return semantics(argc, argv);
  if (command == "grammar") return grammar(argc, argv);
  if (command == "derive") return derive(argc, argv);
  if (command == "map") return map(argc, argv);
  std::cerr << "study read | census | ladder | sample | semantics | grammar | derive | map\n";
  return 2;
}
