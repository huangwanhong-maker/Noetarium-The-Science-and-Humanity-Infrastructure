// Declared languages (ADR 0215): a language as data, whether spoken for centuries, documented from a few speakers, or made today.
//
// A LANGUAGE here is what a corpus needs to read, gloss and generate its items: an inventory of phonemes and an orthography that
// spells them (phonology.hpp), phonotactics, a lexicon whose entries carry a part of speech, a gloss, a meaning for comparison
// across languages and an etymology, affixes with their Leipzig labels, and a syntax: a weighted context-free grammar over phrase
// categories whose terminals are word classes, a part of speech with the affixes a word bears ("N+PL").
//
// A declared language is a model of a language, never the language: a real language's declaration is a documenter's account, with
// its sources; a created language's is its maker's whole definition. Both are read by the same functions.
//
// MORPHOLOGY. A word is a stem with prefixes and suffixes, each affix attaching to declared parts of speech and holding a slot (a
// lower slot nearer the stem). A written word is analysed into every stem and affix chain that spells it; inflection builds the
// word from a stem and a set of affixes. The segmented form and the gloss follow the Leipzig Glossing Rules (glossing.hpp).
//
// SYNTAX. A sentence is parsed by morphe's Earley parser (morphe/formal/earley.hpp) over a grammar built for it: the declared
// productions, and for each word class the rules that rewrite it to the positions of the words whose analyses belong to it, so
// that lexical ambiguity is the parser's to resolve. A rejected sentence is answered by the words read before the parse fails
// and the word classes that could have come next (the frontier of the furthest Earley set).
//
// GENERATION. A sentence is drawn from the grammar as a probabilistic context-free grammar (each production's weight over the
// weights of its left side), words drawn from the lexicon by their weights; the result carries its interlinear gloss, its tree,
// the seed and the digest of the language's canonical text, so that the same seed and the same digest give the same sentence.
// New words are coined from the phonotactics. *Remark.* The sampler is domain-local and general; it is to move to morphe.
//
// HISTORY. Sound changes "a > b / X_Y" (the classical notation, e.g. Campbell 2013, Historical Linguistics, 3rd ed., §2) are
// applied to every morpheme in order, simultaneously within a rule, left to right without overlap, to derive a daughter whose
// entries record the changes that altered them. *Caveat.* Changes are applied to each morpheme alone: an environment spanning a
// morpheme boundary is not seen. Cognacy within a derived family is known by construction.
//
// DISTANCE. LDN, the mean over shared concepts of the Levenshtein distance between the words' phoneme strings divided by the
// longer length, and LDND, LDN divided by the mean of the same between words of different concepts (Wichmann, Holman, Bakker and
// Brown 2010, Evaluating linguistic distance measures, Physica A 389, 3632–3639). Trees by UPGMA (Sokal and Michener 1958, A
// statistical method for evaluating systematic relationships, University of Kansas Science Bulletin 38, 1409–1438), ties broken by
// the first pair in the order of the names. *Remark.* UPGMA names no language and is to move to tyche.

#pragma once

#include <linguistics/glossing/glossing.hpp>
#include <linguistics/languages/phonology.hpp>

#include <archeion/fixity/sha256.hpp>
#include <calx/linalg/dense.hpp>
#include <calx/random/stream.hpp>
#include <morphe/formal/earley.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace linguistics::languages {

struct Etymology {
  enum class Kind { unknown, inherited, borrowed, coined };
  Kind kind = Kind::unknown;
  std::string source_language;       // inherited: the parent; borrowed: the donor
  std::string source_entry;          // the entry's id there
  std::vector<std::string> changes;  // inherited: the sound changes that altered the form, in order
  std::string note;                  // coined: by whom and how
  bool operator==(const Etymology&) const = default;
};

inline const char* kind_name(Etymology::Kind k) {
  switch (k) {
    case Etymology::Kind::inherited: return "inherited";
    case Etymology::Kind::borrowed: return "borrowed";
    case Etymology::Kind::coined: return "coined";
    default: return "unknown";
  }
}

struct Entry {
  std::string id;
  std::string form;      // as the orthography writes it
  std::string category;  // the part of speech: N, V, ADJ, DET, PRO, …
  std::string gloss;     // its lexical gloss, in the metalanguage
  std::string meaning;   // the concept it names, for comparison across languages (a Concepticon id or a gloss of one's own)
  double weight = 1;     // its relative frequency when sentences are drawn
  Etymology etymology;
  bool operator==(const Entry&) const = default;
};

enum class Position { prefix, suffix };

struct Affix {
  std::string id;
  std::string form;                     // as the orthography writes it
  std::string gloss;                    // Leipzig labels: PL, 3SG, PST.IPFV
  Position position = Position::suffix;
  std::vector<std::string> categories;  // the parts of speech it attaches to
  int slot = 0;                         // a lower slot stands nearer the stem
  Etymology etymology;
  bool operator==(const Affix&) const = default;
};

struct Production {
  std::string lhs;
  std::vector<std::string> rhs;  // phrase categories, or word classes CAT or CAT+AFFIX+…
  double weight = 1;
  bool operator==(const Production&) const = default;
};

struct Syntax {
  std::string start = "S";
  std::vector<Production> productions;
  bool empty() const { return productions.empty(); }
};

struct Language {
  std::string id, name;
  std::vector<std::string> codes;      // ISO 639-3, Glottocode: only for a real language
  bool constructed = false;            // made by a person, not acquired
  std::string parent;                  // the language it was derived from
  std::vector<std::string> changes;    // the sound changes that derived it from its parent
  std::vector<Phoneme> inventory;
  Orthography orthography;
  Phonotactics phonotactics;
  std::vector<Entry> lexicon;
  std::vector<Affix> affixes;
  Syntax syntax;
  std::set<std::string> labels;        // grammatical labels of its own, beyond the Leipzig standard
  std::string source;                  // whose account the declaration is, or who made it
};

inline const Phoneme* phoneme(const Language& l, const std::string& symbol) {
  for (const auto& p : l.inventory)
    if (p.symbol == symbol) return &p;
  return nullptr;
}
inline const Entry* entry(const Language& l, const std::string& id) {
  for (const auto& e : l.lexicon)
    if (e.id == id) return &e;
  return nullptr;
}
inline const Affix* affix(const Language& l, const std::string& id) {
  for (const auto& a : l.affixes)
    if (a.id == id) return &a;
  return nullptr;
}
inline bool attaches(const Affix& a, const std::string& category) {
  return std::find(a.categories.begin(), a.categories.end(), category) != a.categories.end();
}

// ---- words: inflection and analysis --------------------------------------------------------------------------------------------

struct Word {
  const Entry* stem = nullptr;
  std::vector<const Affix*> prefixes;  // as written, the outermost first
  std::vector<const Affix*> suffixes;  // as written, the innermost first
};

inline std::string lexical_gloss(const std::string& g) {
  std::string out;
  for (char c : g) out += c == ' ' ? '.' : c;
  return out;
}

inline std::string surface(const Word& w) {
  std::string out;
  for (const auto* a : w.prefixes) out += a->form;
  out += w.stem->form;
  for (const auto* a : w.suffixes) out += a->form;
  return out;
}
inline std::string segmented(const Word& w) {
  std::string out;
  for (const auto* a : w.prefixes) out += a->form + "-";
  out += w.stem->form;
  for (const auto* a : w.suffixes) out += "-" + a->form;
  return out;
}
inline std::string gloss(const Word& w) {
  std::string out;
  for (const auto* a : w.prefixes) out += a->gloss + "-";
  out += lexical_gloss(w.stem->gloss);
  for (const auto* a : w.suffixes) out += "-" + a->gloss;
  return out;
}
// The word class a word belongs to: its part of speech and its affixes' ids, sorted ("N+DEF+PL").
inline std::string signature(const Word& w) {
  std::vector<std::string> ids;
  for (const auto* a : w.prefixes) ids.push_back(a->id);
  for (const auto* a : w.suffixes) ids.push_back(a->id);
  std::sort(ids.begin(), ids.end());
  std::string out = w.stem->category;
  for (const auto& id : ids) out += "+" + id;
  return out;
}

struct WordClass {
  std::string category;
  std::vector<std::string> affixes;  // sorted
};
inline WordClass read_class(const std::string& s) {
  WordClass c;
  std::size_t i = s.find('+');
  c.category = s.substr(0, i);
  while (i != std::string::npos) {
    const std::size_t j = s.find('+', i + 1);
    c.affixes.push_back(s.substr(i + 1, j == std::string::npos ? std::string::npos : j - i - 1));
    i = j;
  }
  std::sort(c.affixes.begin(), c.affixes.end());
  return c;
}
inline std::string class_name(const WordClass& c) {
  std::string out = c.category;
  for (const auto& a : c.affixes) out += "+" + a;
  return out;
}

// A stem inflected with a set of affixes, each placed on its side by its slot; nothing when an affix is unknown, does not attach
// to the stem's part of speech, or two share a side and a slot.
inline std::optional<Word> inflect(const Language& l, const std::string& entry_id, const std::vector<std::string>& affix_ids, std::string* fault = nullptr) {
  const auto fail = [&](const std::string& why) -> std::optional<Word> {
    if (fault) *fault = why;
    return std::nullopt;
  };
  Word w;
  w.stem = entry(l, entry_id);
  if (!w.stem) return fail("no entry " + entry_id);
  for (const auto& id : affix_ids) {
    const Affix* a = affix(l, id);
    if (!a) return fail("no affix " + id);
    if (!attaches(*a, w.stem->category)) return fail("the affix " + id + " does not attach to " + w.stem->category);
    (a->position == Position::prefix ? w.prefixes : w.suffixes).push_back(a);
  }
  const auto by_slot = [](const Affix* a, const Affix* b) { return a->slot < b->slot; };
  std::sort(w.suffixes.begin(), w.suffixes.end(), by_slot);
  std::sort(w.prefixes.begin(), w.prefixes.end(), [](const Affix* a, const Affix* b) { return a->slot > b->slot; });
  for (std::size_t i = 1; i < w.suffixes.size(); i++)
    if (w.suffixes[i]->slot == w.suffixes[i - 1]->slot) return fail("the suffixes " + w.suffixes[i - 1]->id + " and " + w.suffixes[i]->id + " share a slot");
  for (std::size_t i = 1; i < w.prefixes.size(); i++)
    if (w.prefixes[i]->slot == w.prefixes[i - 1]->slot) return fail("the prefixes " + w.prefixes[i - 1]->id + " and " + w.prefixes[i]->id + " share a slot");
  return w;
}

namespace detail {

inline std::vector<std::uint32_t> folded(const Orthography& o, const std::string& s) {
  auto v = cps(s);
  if (o.fold_case)
    for (auto& c : v) c = fold(c);
  return v;
}

// Every way to write `rest` as a chain of affixes of one side attaching to `category`, ordered by slot (prefixes outward from the
// stem read right to left, suffixes outward read left to right).
inline void chains(const Language& l, const std::vector<std::uint32_t>& rest, Position side, const std::string& category,
                   std::vector<const Affix*>& so_far, std::vector<std::vector<const Affix*>>& out, std::size_t depth = 0) {
  if (rest.empty()) { out.push_back(so_far); return; }
  if (depth >= 6) return;
  for (const auto& a : l.affixes) {
    if (a.position != side || !attaches(a, category)) continue;
    const auto f = folded(l.orthography, a.form);
    if (f.empty() || f.size() > rest.size()) continue;
    if (side == Position::suffix) {
      if (!std::equal(f.begin(), f.end(), rest.begin())) continue;
      if (!so_far.empty() && so_far.back()->slot >= a.slot) continue;
      so_far.push_back(&a);
      chains(l, std::vector<std::uint32_t>(rest.begin() + static_cast<long>(f.size()), rest.end()), side, category, so_far, out, depth + 1);
      so_far.pop_back();
    } else {
      // prefixes: peel from the right end (nearest the stem) outward
      if (!std::equal(f.begin(), f.end(), rest.end() - static_cast<long>(f.size()))) continue;
      if (!so_far.empty() && so_far.back()->slot >= a.slot) continue;
      so_far.push_back(&a);
      chains(l, std::vector<std::uint32_t>(rest.begin(), rest.end() - static_cast<long>(f.size())), side, category, so_far, out, depth + 1);
      so_far.pop_back();
    }
  }
}

}  // namespace detail

// Every analysis of a written word into a stem of the lexicon and affixes that spell it.
inline std::vector<Word> analyse(const Language& l, const std::string& written) {
  std::vector<Word> out;
  const auto w = detail::folded(l.orthography, written);
  for (const auto& e : l.lexicon) {
    const auto f = detail::folded(l.orthography, e.form);
    if (f.empty() || f.size() > w.size()) continue;
    for (std::size_t p = 0; p + f.size() <= w.size(); p++) {
      if (!std::equal(f.begin(), f.end(), w.begin() + static_cast<long>(p))) continue;
      std::vector<std::uint32_t> pre(w.begin(), w.begin() + static_cast<long>(p)), suf(w.begin() + static_cast<long>(p + f.size()), w.end());
      std::vector<std::vector<const Affix*>> pres, sufs;
      std::vector<const Affix*> tmp;
      detail::chains(l, pre, Position::prefix, e.category, tmp, pres);
      detail::chains(l, suf, Position::suffix, e.category, tmp, sufs);
      for (const auto& pc : pres)
        for (const auto& sc : sufs) {
          Word x;
          x.stem = &e;
          x.prefixes.assign(pc.rbegin(), pc.rend());
          x.suffixes = sc;
          out.push_back(x);
        }
    }
  }
  return out;
}

// ---- the faults of a declaration ---------------------------------------------------------------------------------------------

inline std::vector<std::string> categories(const Language& l) {
  std::vector<std::string> out;
  for (const auto& e : l.lexicon)
    if (std::find(out.begin(), out.end(), e.category) == out.end()) out.push_back(e.category);
  return out;
}

inline std::vector<std::string> nonterminals(const Syntax& s) {
  std::vector<std::string> out;
  if (!s.empty()) out.push_back(s.start);
  for (const auto& p : s.productions)
    if (std::find(out.begin(), out.end(), p.lhs) == out.end()) out.push_back(p.lhs);
  return out;
}

// The word classes the syntax names (right-side symbols no production rewrites), in order of first use.
inline std::vector<std::string> word_classes(const Syntax& s) {
  const auto nt = nonterminals(s);
  std::vector<std::string> out;
  for (const auto& p : s.productions)
    for (const auto& x : p.rhs)
      if (std::find(nt.begin(), nt.end(), x) == nt.end() && std::find(out.begin(), out.end(), x) == out.end()) out.push_back(x);
  return out;
}

// Every way a declared language fails to be read: its phonemes, its orthography against its inventory, its words against both,
// its affixes' glosses against the Leipzig labels and its own, and its syntax (symbols undefined, word classes that name no part
// of speech or an affix that does not attach, weights not positive, nonterminals that derive no sentence).
inline std::vector<Fault> faults(const Language& l) {
  std::vector<Fault> out;
  if (l.id.empty()) out.push_back({"language", "no id"});
  {  // the declaration's text parts fields by tabs and newlines, lists by " ; ", and a phoneme's features by '|'
    const auto plain = [&](const std::string& v, const std::string& where, bool list = false) {
      if (v.find('\t') != std::string::npos || v.find('\n') != std::string::npos) out.push_back({where, "holds a tab or a newline, which its declaration cannot write"});
      if (list && v.find(" ; ") != std::string::npos) out.push_back({where, "holds \" ; \", which parts a list in its declaration"});
    };
    for (const auto* v : {&l.id, &l.name, &l.parent, &l.source, &l.orthography.punctuation}) plain(*v, "language " + l.id);
    for (const auto& c : l.codes) plain(c, "code");
    for (const auto& c : l.changes) plain(c, "change");
    for (const auto& p : l.inventory)
      for (const auto* v : {&p.place, &p.manner, &p.height, &p.backness})
        if (v->find('|') != std::string::npos) out.push_back({"phoneme /" + p.symbol + "/", "a feature holds '|'"});
    const auto etym = [&](const Etymology& e, const std::string& where) {
      plain(e.source_language, where); plain(e.source_entry, where); plain(e.note, where);
      for (const auto& c : e.changes) plain(c, where, true);
    };
    for (const auto& e : l.lexicon) {
      for (const auto* v : {&e.id, &e.form, &e.category, &e.gloss, &e.meaning}) plain(*v, "entry " + e.id);
      etym(e.etymology, "entry " + e.id);
    }
    for (const auto& a : l.affixes) {
      for (const auto* v : {&a.id, &a.form, &a.gloss}) plain(*v, "affix " + a.id);
      for (const auto& c : a.categories) plain(c, "affix " + a.id, true);
      etym(a.etymology, "affix " + a.id);
    }
  }
  std::set<std::string> symbols;
  for (const auto& p : l.inventory) {
    for (auto& f : phoneme_faults(p, "phoneme /" + p.symbol + "/")) out.push_back(f);
    if (!symbols.insert(p.symbol).second) out.push_back({"phoneme /" + p.symbol + "/", "listed twice"});
  }
  std::set<std::string> spelt;
  for (const auto& g : l.orthography.graphemes) {
    if (g.grapheme.empty()) out.push_back({"orthography", "an empty grapheme"});
    for (const auto& ph : g.phonemes) {
      if (!symbols.count(ph)) out.push_back({"grapheme <" + g.grapheme + ">", "writes /" + ph + "/, which is not in the inventory"});
      if (g.phonemes.size() == 1) spelt.insert(ph);
    }
  }
  if (!l.orthography.empty())
    for (const auto& p : l.inventory)
      if (!spelt.count(p.symbol)) {
        bool in_some = false;
        for (const auto& g : l.orthography.graphemes) in_some |= std::find(g.phonemes.begin(), g.phonemes.end(), p.symbol) != g.phonemes.end();
        if (!in_some) out.push_back({"phoneme /" + p.symbol + "/", "no grapheme writes it"});
      }
  for (const auto& t : l.phonotactics.syllables)
    if (!read_template(t, classes_of(l.phonotactics, l.inventory))) out.push_back({"phonotactics", "the template " + t + " names a class not declared"});
  std::set<std::string> ids;
  const auto check_form = [&](const std::string& where, const std::string& form) {
    if (form.empty()) { out.push_back({where, "an empty form"}); return; }
    if (l.orthography.empty()) return;
    const auto t = transcribe(l.orthography, form);
    for (const auto& f : t.faults) out.push_back({where, f.what + " (" + f.where + ")"});
  };
  for (const auto& e : l.lexicon) {
    const std::string where = "entry " + e.id;
    if (e.id.empty() || !ids.insert(e.id).second) out.push_back({where, "an id empty or used twice"});
    if (e.category.empty()) out.push_back({where, "no part of speech"});
    if (!(e.weight > 0)) out.push_back({where, "a weight that is not positive"});
    check_form(where, e.form);
    if ((e.etymology.kind == Etymology::Kind::inherited || e.etymology.kind == Etymology::Kind::borrowed) && e.etymology.source_language.empty())
      out.push_back({where, std::string("an etymology ") + kind_name(e.etymology.kind) + " from no language"});
  }
  std::set<std::string> aids;
  const auto cats = categories(l);
  for (const auto& a : l.affixes) {
    const std::string where = "affix " + a.id;
    if (a.id.empty() || !aids.insert(a.id).second) out.push_back({where, "an id empty or used twice"});
    if (a.id.find('+') != std::string::npos) out.push_back({where, "an id holding '+'"});
    check_form(where, a.form);
    if (a.categories.empty()) out.push_back({where, "attaches to no part of speech"});
    for (const auto& label : glossing::labels(a.gloss))
      if (!glossing::known_label(label, l.labels)) out.push_back({where, "the label " + label + " is not a Leipzig abbreviation and not declared"});
  }
  if (!l.syntax.empty()) {
    const auto nt = nonterminals(l.syntax);
    bool start_rewritten = false;
    for (const auto& p : l.syntax.productions) {
      start_rewritten |= p.lhs == l.syntax.start;
      if (!(p.weight > 0)) out.push_back({"production " + p.lhs, "a weight that is not positive"});
    }
    if (!start_rewritten) out.push_back({"syntax", "no production rewrites the start " + l.syntax.start});
    for (const auto& wc : word_classes(l.syntax)) {
      const auto c = read_class(wc);
      if (std::find(cats.begin(), cats.end(), c.category) == cats.end()) {
        out.push_back({"word class " + wc, "is neither a phrase category nor a part of speech of the lexicon"});
        continue;
      }
      for (const auto& id : c.affixes) {
        const Affix* a = affix(l, id);
        if (!a) out.push_back({"word class " + wc, "names no affix " + id});
        else if (!attaches(*a, c.category)) out.push_back({"word class " + wc, "the affix " + id + " does not attach to " + c.category});
      }
    }
    // productive nonterminals: least fixpoint
    std::set<std::string> productive;
    for (const auto& wc : word_classes(l.syntax)) productive.insert(wc);
    for (bool changed = true; changed;) {
      changed = false;
      for (const auto& p : l.syntax.productions) {
        if (productive.count(p.lhs)) continue;
        bool all = true;
        for (const auto& x : p.rhs) all = all && productive.count(x);
        if (all) { productive.insert(p.lhs); changed = true; }
      }
    }
    for (const auto& n : nt)
      if (!productive.count(n)) out.push_back({"phrase " + n, "derives no sentence"});
  }
  return out;
}

// ---- canonical text and digest -------------------------------------------------------------------------------------------------

// The declaration as one text in a fixed order, from which its digest is taken: two declarations with the same text generate the
// same sentences from the same seed.
// The declaration of a language as text, one statement a line, in a fixed order: what its digest is taken of, and what
// read_declaration reads back exactly (canonical(read_declaration(canonical(l))) == canonical(l)). Fields within a line are parted
// by tabs or '|', lists within a field by " ; "; no field may hold a tab or a newline (faults() says so).
namespace detail {
inline std::string joined(const std::vector<std::string>& v, const char* sep = " ; ") {
  std::string out;
  for (std::size_t i = 0; i < v.size(); i++) out += (i ? sep : "") + v[i];
  return out;
}
inline std::vector<std::string> parted(const std::string& s, const std::string& sep) {
  std::vector<std::string> out;
  if (s.empty()) return out;
  std::size_t at = 0;
  while (true) {
    const auto k = s.find(sep, at);
    out.push_back(s.substr(at, k == std::string::npos ? std::string::npos : k - at));
    if (k == std::string::npos) break;
    at = k + sep.size();
  }
  return out;
}
inline void etymology_fields(std::ostream& o, const Etymology& e) {
  o << "\t" << kind_name(e.kind) << "\t" << e.source_language << "\t" << e.source_entry << "\t" << joined(e.changes) << "\t" << e.note;
}
}  // namespace detail

inline std::string canonical(const Language& l) {
  std::ostringstream o;
  o.precision(17);
  o << "language " << l.id << "\nname " << l.name << "\nconstructed " << l.constructed << "\nparent " << l.parent << "\nsource " << l.source << "\n";
  for (const auto& c : l.codes) o << "code " << c << "\n";
  for (const auto& c : l.changes) o << "change " << c << "\n";
  for (const auto& p : l.inventory)
    o << "phoneme " << p.symbol << " " << p.consonant << " " << p.place << "|" << p.manner << "|" << p.voiced << "|" << p.height << "|" << p.backness << "|" << p.rounded
      << "|" << p.declared << "\n";
  o << "fold " << l.orthography.fold_case << "\npunctuation " << l.orthography.punctuation << "\n";
  for (const auto& g : l.orthography.graphemes) {
    o << "grapheme " << g.grapheme << " >";
    for (const auto& p : g.phonemes) o << " " << p;
    o << "\n";
  }
  for (const auto& [k, v] : l.phonotactics.classes) {
    o << "class " << k << " =";
    for (const auto& p : v) o << " " << p;
    o << "\n";
  }
  for (const auto& t : l.phonotactics.syllables) o << "syllable " << t << "\n";
  for (const auto& e : l.lexicon) {
    o << "entry " << e.id << "\t" << e.form << "\t" << e.category << "\t" << e.gloss << "\t" << e.meaning << "\t" << e.weight;
    detail::etymology_fields(o, e.etymology);
    o << "\n";
  }
  for (const auto& a : l.affixes) {
    o << "affix " << a.id << "\t" << a.form << "\t" << a.gloss << "\t" << (a.position == Position::prefix ? "prefix" : "suffix") << "\t" << a.slot << "\t"
      << detail::joined(a.categories);
    detail::etymology_fields(o, a.etymology);
    o << "\n";
  }
  o << "start " << l.syntax.start << "\n";
  for (const auto& p : l.syntax.productions) {
    o << "production " << p.lhs << " ->";
    for (const auto& x : p.rhs) o << " " << x;
    o << " @" << p.weight << "\n";
  }
  for (const auto& x : l.labels) o << "label " << x << "\n";
  return o.str();
}

// A language read from its declaration's text; a line that does not read is a fault, with its number, and is skipped.
inline Language read_declaration(const std::string& text, std::vector<Fault>* faults = nullptr) {
  Language l;
  l.orthography.punctuation.clear();
  l.syntax.start.clear();
  bool punctuation = false;
  const auto fault = [&](std::size_t n, const std::string& why) {
    if (faults) faults->push_back({"line " + std::to_string(n), why});
  };
  const auto etymology = [&](const std::vector<std::string>& f, std::size_t at, Etymology& e) {
    if (f.size() < at + 5) return false;
    const auto& k = f[at];
    e.kind = k == "inherited" ? Etymology::Kind::inherited : k == "borrowed" ? Etymology::Kind::borrowed : k == "coined" ? Etymology::Kind::coined : Etymology::Kind::unknown;
    e.source_language = f[at + 1];
    e.source_entry = f[at + 2];
    e.changes = detail::parted(f[at + 3], " ; ");
    e.note = f[at + 4];
    return true;
  };
  const auto boolean = [](const std::string& s) { return s == "1" || s == "true"; };
  std::istringstream in(text);
  std::string line;
  std::size_t n = 0;
  while (std::getline(in, line)) {
    n++;
    if (line.empty()) continue;
    const auto sp = line.find(' ');
    const std::string key = line.substr(0, sp);
    const std::string rest = sp == std::string::npos ? "" : line.substr(sp + 1);
    if (key == "language") l.id = rest;
    else if (key == "name") l.name = rest;
    else if (key == "constructed") l.constructed = boolean(rest);
    else if (key == "parent") l.parent = rest;
    else if (key == "source") l.source = rest;
    else if (key == "code") l.codes.push_back(rest);
    else if (key == "change") l.changes.push_back(rest);
    else if (key == "fold") l.orthography.fold_case = boolean(rest);
    else if (key == "punctuation") { l.orthography.punctuation = rest; punctuation = true; }
    else if (key == "phoneme") {
      const auto s2 = rest.find(' ');
      const auto s3 = s2 == std::string::npos ? s2 : rest.find(' ', s2 + 1);
      if (s3 == std::string::npos) { fault(n, "a phoneme is its symbol, whether it is a consonant, and seven features parted by '|'"); continue; }
      const auto f = detail::parted(rest.substr(s3 + 1), "|");
      if (f.size() != 7) { fault(n, "a phoneme has seven features parted by '|'"); continue; }
      Phoneme p;
      p.symbol = rest.substr(0, s2);
      p.consonant = boolean(rest.substr(s2 + 1, s3 - s2 - 1));
      p.place = f[0]; p.manner = f[1]; p.voiced = boolean(f[2]); p.height = f[3]; p.backness = f[4]; p.rounded = boolean(f[5]); p.declared = boolean(f[6]);
      if (!p.declared)
        if (const auto known = lookup(p.symbol)) p.modifiers = known->modifiers;
      l.inventory.push_back(p);
    } else if (key == "grapheme") {
      const auto gt = rest.find(" >");
      if (gt == std::string::npos) { fault(n, "a grapheme is written 'grapheme g > p q …'"); continue; }
      Grapheme g;
      g.grapheme = rest.substr(0, gt);
      std::istringstream ps(rest.substr(gt + 2));
      for (std::string p; ps >> p;) g.phonemes.push_back(p);
      l.orthography.graphemes.push_back(g);
    } else if (key == "class") {
      const auto eq = rest.find(" =");
      if (eq == std::string::npos) { fault(n, "a class is written 'class K = p q …'"); continue; }
      auto& v = l.phonotactics.classes[rest.substr(0, eq)];
      std::istringstream ps(rest.substr(eq + 2));
      for (std::string p; ps >> p;) v.push_back(p);
    } else if (key == "syllable") l.phonotactics.syllables.push_back(rest);
    else if (key == "entry") {
      const auto f = detail::parted(rest, "\t");
      Entry e;
      if (f.size() < 6) { fault(n, "an entry has an id, form, category, gloss, meaning and weight parted by tabs"); continue; }
      e.id = f[0]; e.form = f[1]; e.category = f[2]; e.gloss = f[3]; e.meaning = f[4];
      e.weight = std::strtod(f[5].c_str(), nullptr);
      if (f.size() > 6 && !etymology(f, 6, e.etymology)) { fault(n, "an entry's etymology has a kind, source language, source entry, changes and note"); continue; }
      l.lexicon.push_back(e);
    } else if (key == "affix") {
      const auto f = detail::parted(rest, "\t");
      if (f.size() < 6) { fault(n, "an affix has an id, form, gloss, position, slot and categories parted by tabs"); continue; }
      Affix a;
      a.id = f[0]; a.form = f[1]; a.gloss = f[2];
      a.position = f[3] == "prefix" ? Position::prefix : Position::suffix;
      a.slot = std::atoi(f[4].c_str());
      a.categories = detail::parted(f[5], " ; ");
      if (f.size() > 6 && !etymology(f, 6, a.etymology)) { fault(n, "an affix's etymology has a kind, source language, source entry, changes and note"); continue; }
      l.affixes.push_back(a);
    } else if (key == "start") l.syntax.start = rest;
    else if (key == "production") {
      const auto arrow = rest.find(" ->");
      const auto at = rest.rfind(" @");
      if (arrow == std::string::npos || at == std::string::npos || at < arrow) { fault(n, "a production is written 'production A -> x y @weight'"); continue; }
      Production p;
      p.lhs = rest.substr(0, arrow);
      std::istringstream xs(rest.substr(arrow + 3, at - arrow - 3));
      for (std::string x; xs >> x;) p.rhs.push_back(x);
      p.weight = std::strtod(rest.c_str() + at + 2, nullptr);
      l.syntax.productions.push_back(p);
    } else if (key == "label") l.labels.insert(rest);
    else fault(n, "'" + key + "' is not a statement of a declaration");
  }
  if (!punctuation) l.orthography.punctuation = Orthography{}.punctuation;
  if (l.syntax.start.empty()) l.syntax.start = "S";
  return l;
}

inline std::string digest(const Language& l) { return archeion::fixity::sha256_hex(canonical(l)); }

// ---- syntax: parsing -------------------------------------------------------------------------------------------------------------

struct Constituent {
  std::string label;  // a phrase category, a word class, or the word itself at a leaf
  std::size_t begin = 0, end = 0;  // in words
  std::vector<Constituent> children;
  bool leaf = false;
};

inline std::string bracketed(const Constituent& c) {
  if (c.leaf) return c.label;
  std::string out = "[" + c.label;
  for (const auto& k : c.children) out += " " + bracketed(k);
  return out + "]";
}

struct Parse {
  bool accepts = false;
  std::vector<Token> tokens;
  std::vector<std::vector<Word>> analyses;  // every analysis of each word
  std::vector<Word> chosen;                 // the analysis the parse used, word by word
  Constituent tree;
  std::size_t furthest = 0;                 // the words read before the parse fails
  std::vector<std::string> expected;        // the word classes that could have come next
  double log_probability = 0;               // of the tree's productions, each weight over its left side's
  std::vector<Fault> faults;                // words no analysis reads
};

// A sentence parsed by the language's syntax.
inline Parse parse(const Language& l, const std::string& sentence) {
  Parse out;
  out.tokens = words(sentence, l.orthography.punctuation);
  for (const auto& t : out.tokens) {
    out.analyses.push_back(analyse(l, t.text));
    if (out.analyses.back().empty()) out.faults.push_back({"word " + std::to_string(out.analyses.size()) + " (" + t.text + ")", "no entry and affixes spell it"});
  }
  if (l.syntax.empty()) { out.faults.push_back({"syntax", "the language declares no syntax"}); return out; }
  const auto nt = nonterminals(l.syntax);
  const auto wcs = word_classes(l.syntax);
  morphe::formal::Grammar g;
  const std::size_t n = out.tokens.size();
  g.terminals = n + 1;  // the words' positions, and one terminal no sentence holds
  std::map<std::string, morphe::formal::Symbol> sym;
  for (const auto& x : nt) sym[x] = g.add_nonterminal(x);
  for (const auto& x : wcs) sym[x] = g.add_nonterminal(x);
  std::vector<double> share;
  std::map<std::string, double> total;
  for (const auto& p : l.syntax.productions) total[p.lhs] += p.weight;
  for (const auto& p : l.syntax.productions) {
    morphe::formal::Form rhs;
    for (const auto& x : p.rhs) rhs.push_back(sym.at(x));
    g.add(sym.at(p.lhs), rhs);
    share.push_back(p.weight / total[p.lhs]);
  }
  const std::size_t declared = g.rules.size();
  std::vector<std::pair<std::size_t, std::size_t>> lexical;  // rule − declared → (word, analysis)
  for (const auto& wc : wcs) {
    const auto c = read_class(wc);
    for (std::size_t i = 0; i < n; i++)
      for (std::size_t a = 0; a < out.analyses[i].size(); a++)
        if (signature(out.analyses[i][a]) == class_name(c)) {
          g.add(sym.at(wc), morphe::formal::Form{static_cast<morphe::formal::Symbol>(i)});
          lexical.push_back({i, a});
        }
  }
  const std::size_t lexical_end = g.rules.size();
  for (const auto& wc : wcs) g.add(sym.at(wc), morphe::formal::Form{static_cast<morphe::formal::Symbol>(n)});
  morphe::formal::Earley earley(g);
  std::vector<morphe::formal::Symbol> w(n);
  for (std::size_t i = 0; i < n; i++) w[i] = static_cast<morphe::formal::Symbol>(i);
  const auto r = earley.parse(w, true);
  out.accepts = r.accepts;
  out.furthest = r.furthest;
  for (const auto& [rule, dot] : r.frontier) {
    (void)dot;
    if (rule >= lexical_end) {
      const std::string name = g.nonterminals[g.index(g.rules[rule].lhs[0])];
      if (std::find(out.expected.begin(), out.expected.end(), name) == out.expected.end()) out.expected.push_back(name);
    }
  }
  std::sort(out.expected.begin(), out.expected.end());
  if (!r.accepts) return out;
  out.chosen.resize(n);
  std::function<Constituent(const morphe::formal::ParseTree&)> build = [&](const morphe::formal::ParseTree& t) {
    Constituent c;
    c.begin = t.begin;
    c.end = t.end;
    const auto rule = static_cast<std::size_t>(t.rule);
    c.label = g.nonterminals[g.index(g.rules[rule].lhs[0])];
    if (rule < declared) {
      out.log_probability += std::log(share[rule]);
      for (const auto& k : t.children) c.children.push_back(build(k));
    } else {
      const auto [i, a] = lexical[rule - declared];
      out.chosen[i] = out.analyses[i][a];
      Constituent leaf;
      leaf.leaf = true;
      leaf.label = out.tokens[i].text;
      leaf.begin = i;
      leaf.end = i + 1;
      c.children.push_back(leaf);
    }
    return c;
  };
  out.tree = build(r.tree);
  return out;
}

// The interlinear gloss of a parsed sentence: each word's segmentation and gloss from the analysis the parse used, the literal
// translation put together from the stems' glosses.
inline glossing::Interlinear interlinear(const Language& l, const std::string& text, const std::vector<Token>& tokens, const std::vector<Word>& chosen) {
  glossing::Interlinear g;
  g.language = l.id;
  g.text = text;
  std::string lit;
  for (std::size_t i = 0; i < chosen.size(); i++) {
    g.words.push_back(i < tokens.size() ? tokens[i].text : surface(chosen[i]));
    g.segmented.push_back(segmented(chosen[i]));
    g.glosses.push_back(gloss(chosen[i]));
    lit += (lit.empty() ? "" : " ") + chosen[i].stem->gloss;
  }
  g.translation = lit;
  g.literal = true;
  return g;
}

// ---- generation ------------------------------------------------------------------------------------------------------------------

struct Generated {
  std::string text;
  glossing::Interlinear gloss;
  Constituent tree;
  std::vector<Word> words;
  double log_probability = 0;  // of the productions drawn, and of the words drawn within their classes
  std::uint64_t seed = 0;
  std::size_t attempt = 0;     // the draws a too deep tree spent before this one
  std::string language_digest;
};

namespace detail {

template <class T>
std::size_t draw(calx::random::Stream& r, const std::vector<T>& items, const std::function<double(const T&)>& weight, double* p = nullptr) {
  double total = 0;
  for (const auto& x : items) total += weight(x);
  double u = r.uniform() * total;
  for (std::size_t i = 0; i < items.size(); i++) {
    u -= weight(items[i]);
    if (u < 0 || i + 1 == items.size()) {
      if (p) *p = weight(items[i]) / total;
      return i;
    }
  }
  return 0;
}

}  // namespace detail

// A sentence drawn from the language's syntax as a probabilistic context-free grammar. Draws whose tree would pass max_depth are
// abandoned and counted; nothing when every attempt is. The stream is calx's (seed, "GEN\0", 1, 0).
inline std::optional<Generated> generate(const Language& l, std::uint64_t seed, std::size_t max_depth = 12, std::size_t attempts = 64, std::string* fault = nullptr) {
  if (!faults(l).empty()) {
    if (fault) *fault = "the language has faults: " + faults(l)[0].where + ": " + faults(l)[0].what;
    return std::nullopt;
  }
  if (l.syntax.empty()) {
    if (fault) *fault = "the language declares no syntax";
    return std::nullopt;
  }
  calx::random::Stream r(seed, 0x47454e00u, 1, 0);
  const auto nt = nonterminals(l.syntax);
  std::map<std::string, std::vector<const Production*>> by;
  for (const auto& p : l.syntax.productions) by[p.lhs].push_back(&p);
  std::map<std::string, std::vector<const Entry*>> by_cat;
  for (const auto& e : l.lexicon) by_cat[e.category].push_back(&e);
  for (std::size_t attempt = 0; attempt < attempts; attempt++) {
    Generated g;
    g.seed = seed;
    g.attempt = attempt;
    bool too_deep = false;
    std::function<Constituent(const std::string&, std::size_t)> grow = [&](const std::string& x, std::size_t depth) {
      Constituent c;
      c.label = x;
      if (too_deep) return c;
      if (depth > max_depth) { too_deep = true; return c; }
      if (by.count(x)) {
        double p = 1;
        const auto& options = by.at(x);
        const auto k = detail::draw<const Production*>(r, options, [](const Production* const& q) { return q->weight; }, &p);
        g.log_probability += std::log(p);
        c.begin = g.words.size();
        for (const auto& y : options[k]->rhs) c.children.push_back(grow(y, depth + 1));
        c.end = g.words.size();
        return c;
      }
      const auto wc = read_class(x);
      const auto& stems = by_cat.at(wc.category);
      double p = 1;
      const auto k = detail::draw<const Entry*>(r, stems, [](const Entry* const& e) { return e->weight; }, &p);
      g.log_probability += std::log(p);
      auto w = inflect(l, stems[k]->id, wc.affixes);
      Constituent leaf;
      leaf.leaf = true;
      leaf.label = surface(*w);
      leaf.begin = g.words.size();
      leaf.end = leaf.begin + 1;
      c.begin = leaf.begin;
      c.end = leaf.end;
      g.words.push_back(*w);
      c.children.push_back(leaf);
      return c;
    };
    g.tree = grow(l.syntax.start, 0);
    if (too_deep) continue;
    for (const auto& w : g.words) g.text += (g.text.empty() ? "" : " ") + surface(w);
    g.text += ".";
    g.gloss = interlinear(l, g.text, {}, g.words);
    g.language_digest = digest(l);
    return g;
  }
  if (fault) *fault = "every one of " + std::to_string(attempts) + " draws passed the depth " + std::to_string(max_depth);
  return std::nullopt;
}

// New words coined from the phonotactics: syllables drawn from the templates (each optional slot filled half the time), each class's
// phonemes uniformly, until `count` words are found whose spelling is new (not in the lexicon, not in `avoid`, not coined before).
// The stream is calx's (seed, "COIN", 1, 0). Nothing for a language without templates or an orthography that cannot spell them.
inline std::vector<std::vector<std::string>> coin(const Language& l, std::size_t count, std::uint64_t seed, std::size_t min_syllables = 1,
                                                  std::size_t max_syllables = 3, const std::set<std::string>& avoid = {}) {
  std::vector<std::vector<std::string>> out;
  const auto cl = classes_of(l.phonotactics, l.inventory);
  std::vector<std::vector<Slot>> templates;
  for (const auto& t : l.phonotactics.syllables)
    if (auto s = read_template(t, cl)) templates.push_back(*s);
  if (templates.empty() || max_syllables < min_syllables) return out;
  std::set<std::string> seen(avoid);
  for (const auto& e : l.lexicon) seen.insert(e.form);
  calx::random::Stream r(seed, 0x434f494eu, 1, 0);
  for (std::size_t tries = 0; out.size() < count && tries < 1000 * (count + 1); tries++) {
    const std::size_t syllables = min_syllables + r.below(max_syllables - min_syllables + 1);
    std::vector<std::string> word;
    for (std::size_t s = 0; s < syllables; s++) {
      const auto& tpl = templates[r.below(templates.size())];
      for (const auto& slot : tpl) {
        if (slot.optional && r.uniform() < 0.5) continue;
        const auto& members = cl.at(slot.klass);
        if (members.empty()) continue;
        word.push_back(members[r.below(members.size())]);
      }
    }
    if (word.empty() || !syllabify(l.phonotactics, l.inventory, word)) continue;
    const auto spelt = spell(l.orthography, word);
    if (!spelt || seen.count(*spelt)) continue;
    seen.insert(*spelt);
    out.push_back(word);
  }
  return out;
}

// ---- sound change ----------------------------------------------------------------------------------------------------------------

struct Change {
  std::string text;
  std::vector<std::string> target;       // phonemes or classes; empty: an insertion
  std::vector<std::string> replacement;  // phonemes, or one class mapped member by member; empty: a deletion
  std::vector<std::string> before, after;  // the environment; "#" a word's edge
};

namespace detail {

inline std::vector<std::string> elements(const std::string& s, const std::set<std::string>& names, std::string* fault) {
  std::vector<std::string> out;
  std::size_t i = 0;
  while (i < s.size()) {
    if (s[i] == ' ') { i++; continue; }
    std::size_t best = 0;
    for (const auto& n : names)
      if (n.size() > best && s.compare(i, n.size(), n) == 0) best = n.size();
    if (!best) {
      if (fault) *fault = "\"" + s.substr(i) + "\" begins with no phoneme or class";
      return {};
    }
    out.push_back(s.substr(i, best));
    i += best;
  }
  return out;
}

inline std::string trim(const std::string& s) {
  std::size_t a = s.find_first_not_of(' '), b = s.find_last_not_of(' ');
  return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}

}  // namespace detail

// A rule "target > replacement / before_after" read against the phonemes and classes it may name; "∅" or "0" is nothing, "#" a
// word's edge. New phonemes in a replacement must be IPA symbols the table knows.
inline std::optional<Change> read_change(const std::string& rule, const std::set<std::string>& phonemes,
                                         const std::map<std::string, std::vector<std::string>>& classes, std::string* fault = nullptr) {
  const auto fail = [&](const std::string& why) -> std::optional<Change> {
    if (fault) *fault = rule + ": " + why;
    return std::nullopt;
  };
  Change c;
  c.text = rule;
  const auto gt = rule.find('>');
  if (gt == std::string::npos) return fail("no '>'");
  const auto slash = rule.find('/', gt);
  std::string target = detail::trim(rule.substr(0, gt));
  std::string replacement = detail::trim(rule.substr(gt + 1, slash == std::string::npos ? std::string::npos : slash - gt - 1));
  std::string env = slash == std::string::npos ? "_" : detail::trim(rule.substr(slash + 1));
  std::set<std::string> names(phonemes);
  for (const auto& [k, _] : classes) names.insert(k);
  names.insert("#");
  std::set<std::string> with_new(names);
  // a replacement may bring a phoneme the language did not have: any IPA symbol the table knows
  for (const auto& row : detail::ipa()) with_new.insert(row.symbol);
  for (const auto& p : phonemes) with_new.insert(p);
  for (const auto& m : detail::modifier_marks())
    for (const auto& row : detail::ipa()) with_new.insert(std::string(row.symbol) + m);
  std::string why;
  if (!(target == "∅" || target == "0" || target.empty())) {
    c.target = detail::elements(target, names, &why);
    if (c.target.empty()) return fail("target " + why);
    for (const auto& x : c.target)
      if (x == "#") return fail("an edge cannot be a target");
  }
  if (!(replacement == "∅" || replacement == "0" || replacement.empty())) {
    c.replacement = detail::elements(replacement, with_new, &why);
    if (c.replacement.empty()) return fail("replacement " + why);
    for (const auto& x : c.replacement)
      if (x == "#") return fail("an edge cannot be a replacement");
  }
  if (c.target.empty() && c.replacement.empty()) return fail("nothing becomes nothing");
  const bool class_map = c.replacement.size() == 1 && classes.count(c.replacement[0]);
  if (class_map) {
    if (c.target.size() != 1 || !classes.count(c.target[0]) || classes.at(c.target[0]).size() != classes.at(c.replacement[0]).size())
      return fail("a class becomes a class only when the target is one class of the same size");
  } else {
    for (const auto& x : c.replacement)
      if (classes.count(x)) return fail("the replacement names the class " + x + " among other elements");
  }
  const auto us = env.find('_');
  if (us == std::string::npos || env.find('_', us + 1) != std::string::npos) return fail("the environment needs exactly one '_'");
  const std::string b = detail::trim(env.substr(0, us)), a = detail::trim(env.substr(us + 1));
  if (!b.empty()) {
    c.before = detail::elements(b, names, &why);
    if (c.before.empty()) return fail("environment " + why);
  }
  if (!a.empty()) {
    c.after = detail::elements(a, names, &why);
    if (c.after.empty()) return fail("environment " + why);
  }
  for (std::size_t i = 1; i < c.before.size(); i++)
    if (c.before[i] == "#") return fail("an edge stands only at the start of what precedes");
  for (std::size_t i = 0; i + 1 < c.after.size(); i++)
    if (c.after[i] == "#") return fail("an edge stands only at the end of what follows");
  return c;
}

// The word after one change: every place where the target and its environment match in the input, left to right without overlap,
// rewritten at once.
inline std::vector<std::string> apply(const Change& c, const std::vector<std::string>& w, const std::map<std::string, std::vector<std::string>>& classes) {
  const auto is = [&](const std::string& el, const std::string& ph) {
    if (el == ph) return true;
    const auto it = classes.find(el);
    return it != classes.end() && std::find(it->second.begin(), it->second.end(), ph) != it->second.end();
  };
  const std::size_t n = w.size(), k = c.target.size();
  const auto env = [&](std::size_t i) {
    std::size_t j = i;
    for (auto e = c.before.rbegin(); e != c.before.rend(); ++e) {
      if (*e == "#") { if (j != 0) return false; continue; }
      if (j == 0 || !is(*e, w[j - 1])) return false;
      j--;
    }
    j = i + k;
    for (const auto& e : c.after) {
      if (e == "#") { if (j != n) return false; continue; }
      if (j >= n || !is(e, w[j])) return false;
      j++;
    }
    return true;
  };
  std::vector<std::string> out;
  std::size_t i = 0;
  if (k == 0) {
    for (i = 0; i <= n; i++) {
      if (env(i)) out.insert(out.end(), c.replacement.begin(), c.replacement.end());
      if (i < n) out.push_back(w[i]);
    }
    return out;
  }
  while (i < n) {
    bool m = i + k <= n;
    for (std::size_t t = 0; m && t < k; t++) m = is(c.target[t], w[i + t]);
    if (m && env(i)) {
      if (c.replacement.size() == 1 && classes.count(c.replacement[0])) {
        const auto& from = classes.at(c.target[0]);
        const auto& to = classes.at(c.replacement[0]);
        const auto at = static_cast<std::size_t>(std::find(from.begin(), from.end(), w[i]) - from.begin());
        out.push_back(to[at]);
      } else {
        out.insert(out.end(), c.replacement.begin(), c.replacement.end());
      }
      i += k;
    } else {
      out.push_back(w[i]);
      i++;
    }
  }
  return out;
}

struct Derivation {
  Language daughter;
  std::vector<Fault> faults;
};

// A daughter derived from a parent by sound changes applied to every morpheme in order. Its inventory is the phonemes its forms
// hold; its orthography keeps the parent's grapheme for a phoneme it kept and writes a new phoneme by its IPA symbol; its entries
// and affixes keep their ids and record, as inherited, the changes that altered them; its syntax and labels are the parent's.
inline Derivation derive(const Language& parent, const std::vector<std::string>& rules, const std::string& id, const std::string& name) {
  Derivation out;
  Language& d = out.daughter;
  d.id = id;
  d.name = name;
  d.constructed = parent.constructed;
  d.parent = parent.id;
  d.changes = rules;
  d.syntax = parent.syntax;
  d.labels = parent.labels;
  d.source = "derived from " + parent.id + " by " + std::to_string(rules.size()) + " sound changes";
  auto classes = classes_of(parent.phonotactics, parent.inventory);
  std::set<std::string> symbols;
  for (const auto& p : parent.inventory) symbols.insert(p.symbol);
  std::vector<Change> changes;
  for (const auto& r : rules) {
    std::string why;
    auto c = read_change(r, symbols, classes, &why);
    if (!c) { out.faults.push_back({"change", why}); continue; }
    // a phoneme a change brings joins the classes C or V by its features
    for (const auto& x : c->replacement)
      if (!classes.count(x) && !symbols.count(x)) {
        symbols.insert(x);
        if (auto p = lookup(x)) classes[p->consonant ? "C" : "V"].push_back(x);
      }
    changes.push_back(*c);
  }
  if (!out.faults.empty()) return out;
  const auto evolve = [&](const std::string& form, std::vector<std::string>& applied, const std::string& where) {
    const auto t = transcribe(parent.orthography, form);
    for (const auto& f : t.faults) out.faults.push_back({where, f.what});
    std::vector<std::string> w = t.phonemes;
    for (const auto& c : changes) {
      auto v = apply(c, w, classes);
      if (v != w) applied.push_back(c.text);
      w = std::move(v);
    }
    return w;
  };
  std::vector<std::pair<std::size_t, std::vector<std::string>>> entry_forms, affix_forms;
  std::vector<std::string> order;
  std::set<std::string> present;
  const auto note = [&](const std::vector<std::string>& w) {
    for (const auto& p : w)
      if (present.insert(p).second) order.push_back(p);
  };
  for (std::size_t i = 0; i < parent.lexicon.size(); i++) {
    Entry e = parent.lexicon[i];
    std::vector<std::string> applied;
    auto w = evolve(e.form, applied, "entry " + e.id);
    if (w.empty()) out.faults.push_back({"entry " + e.id, "every sound of the form was lost"});
    note(w);
    e.etymology = {Etymology::Kind::inherited, parent.id, parent.lexicon[i].id, applied, ""};
    d.lexicon.push_back(e);
    entry_forms.push_back({i, w});
  }
  for (std::size_t i = 0; i < parent.affixes.size(); i++) {
    Affix a = parent.affixes[i];
    std::vector<std::string> applied;
    auto w = evolve(a.form, applied, "affix " + a.id);
    if (w.empty()) out.faults.push_back({"affix " + a.id, "every sound of the affix was lost"});
    note(w);
    a.etymology = {Etymology::Kind::inherited, parent.id, parent.affixes[i].id, applied, ""};
    d.affixes.push_back(a);
    affix_forms.push_back({i, w});
  }
  // the inventory in the parent's order, new phonemes after
  for (const auto& p : parent.inventory)
    if (present.count(p.symbol)) d.inventory.push_back(p);
  for (const auto& s : order)
    if (!phoneme(parent, s)) {
      if (auto p = lookup(s)) d.inventory.push_back(*p);
      else out.faults.push_back({"phoneme /" + s + "/", "not in the IPA table"});
    }
  d.orthography.fold_case = parent.orthography.fold_case;
  d.orthography.punctuation = parent.orthography.punctuation;
  for (const auto& p : d.inventory) {
    std::string g = p.symbol;
    for (const auto& x : parent.orthography.graphemes)
      if (x.phonemes == std::vector<std::string>{p.symbol}) { g = x.grapheme; break; }
    d.orthography.graphemes.push_back({g, {p.symbol}});
  }
  // every form spelt and read back to the same phonemes, or the orthography is ambiguous and said so
  const auto put = [&](const std::string& where, const std::vector<std::string>& w, std::string& form) {
    auto s = spell(d.orthography, w);
    if (!s) { out.faults.push_back({where, "cannot be spelt"}); return; }
    if (transcribe(d.orthography, *s).phonemes != w) out.faults.push_back({where, "\"" + *s + "\" does not read back as it was spelt"});
    form = *s;
  };
  for (auto& [i, w] : entry_forms) put("entry " + d.lexicon[i].id, w, d.lexicon[i].form);
  for (auto& [i, w] : affix_forms) put("affix " + d.affixes[i].id, w, d.affixes[i].form);
  d.phonotactics.syllables = parent.phonotactics.syllables;
  for (const auto& [k, members] : parent.phonotactics.classes) {
    if (k == "C" || k == "V") continue;
    for (const auto& m : members)
      if (present.count(m)) d.phonotactics.classes[k].push_back(m);
  }
  return out;
}

// The entry an entry descends from at the root of a family: following inherited etymologies through the languages given.
inline std::pair<std::string, std::string> root(const std::vector<Language>& family, const std::string& language, const std::string& entry_id) {
  std::string l = language, e = entry_id;
  for (std::size_t guard = 0; guard < family.size() + 1; guard++) {
    const Language* x = nullptr;
    for (const auto& y : family)
      if (y.id == l) x = &y;
    if (!x) break;
    const Entry* en = entry(*x, e);
    if (!en || en->etymology.kind != Etymology::Kind::inherited) break;
    l = en->etymology.source_language;
    e = en->etymology.source_entry;
  }
  return {l, e};
}

inline bool cognate(const std::vector<Language>& family, const std::string& la, const std::string& ea, const std::string& lb, const std::string& eb) {
  return root(family, la, ea) == root(family, lb, eb);
}

// The number of sound changes on the path between two languages of a family through their nearest common ancestor; nothing when
// they share none.
inline std::optional<std::size_t> changes_between(const std::vector<Language>& family, const std::string& a, const std::string& b) {
  const auto chain = [&](const std::string& start) {
    std::vector<std::pair<std::string, std::size_t>> out;  // (language, changes from start up to it)
    std::string l = start;
    std::size_t acc = 0;
    for (std::size_t guard = 0; guard <= family.size() && !l.empty(); guard++) {
      out.push_back({l, acc});
      const Language* x = nullptr;
      for (const auto& y : family)
        if (y.id == l) x = &y;
      if (!x) break;
      acc += x->changes.size();
      l = x->parent;
    }
    return out;
  };
  const auto ca = chain(a), cb = chain(b);
  for (const auto& [la, da] : ca)
    for (const auto& [lb, db] : cb)
      if (la == lb) return da + db;
  return std::nullopt;
}

// ---- distances and trees ---------------------------------------------------------------------------------------------------------

inline std::size_t levenshtein(const std::vector<std::string>& a, const std::vector<std::string>& b) {
  std::vector<std::size_t> prev(b.size() + 1), cur(b.size() + 1);
  for (std::size_t j = 0; j <= b.size(); j++) prev[j] = j;
  for (std::size_t i = 1; i <= a.size(); i++) {
    cur[0] = i;
    for (std::size_t j = 1; j <= b.size(); j++) cur[j] = std::min({prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + (a[i - 1] == b[j - 1] ? 0 : 1)});
    std::swap(prev, cur);
  }
  return prev[b.size()];
}

inline double ldn(const std::vector<std::string>& a, const std::vector<std::string>& b) {
  const std::size_t m = std::max(a.size(), b.size());
  return m ? static_cast<double>(levenshtein(a, b)) / static_cast<double>(m) : 0.0;
}

struct Distance {
  double ldn = 0, ldnd = 0;
  std::size_t concepts = 0;  // shared concepts compared
  std::size_t skipped = 0;   // words that could not be transcribed
};

// LDN and LDND between two languages over the concepts both lexicons name (the first entry for each meaning).
inline Distance distance(const Language& x, const Language& y) {
  Distance d;
  std::map<std::string, std::vector<std::string>> fx, fy;
  const auto read = [&](const Language& l, std::map<std::string, std::vector<std::string>>& f) {
    for (const auto& e : l.lexicon) {
      if (e.meaning.empty() || f.count(e.meaning)) continue;
      const auto t = transcribe(l.orthography, e.form);
      if (!t.faults.empty()) { d.skipped++; continue; }
      f[e.meaning] = t.phonemes;
    }
  };
  read(x, fx);
  read(y, fy);
  std::vector<std::string> shared;
  for (const auto& [c, _] : fx)
    if (fy.count(c)) shared.push_back(c);
  d.concepts = shared.size();
  if (shared.empty()) return d;
  double same = 0, diff = 0;
  std::size_t nd = 0;
  for (const auto& c : shared) same += ldn(fx[c], fy[c]);
  for (const auto& c : shared)
    for (const auto& e : shared)
      if (c != e) { diff += ldn(fx[c], fy[e]); nd++; }
  d.ldn = same / static_cast<double>(shared.size());
  d.ldnd = nd && diff > 0 ? d.ldn / (diff / static_cast<double>(nd)) : 0.0;
  return d;
}

struct Tree {
  std::vector<std::string> leaves;
  struct Node {
    long left = -1, right = -1;  // children; −1 at a leaf
    double height = 0;
    std::vector<std::size_t> members;  // the leaves beneath
  };
  std::vector<Node> nodes;  // the leaves first, then the joins in the order made; the root last

  std::string newick() const {
    std::function<std::string(std::size_t)> go = [&](std::size_t i) -> std::string {
      const auto& n = nodes[i];
      if (n.left < 0) return leaves[i];
      const auto& l = nodes[static_cast<std::size_t>(n.left)];
      const auto& r = nodes[static_cast<std::size_t>(n.right)];
      std::ostringstream o;
      o.precision(6);
      o << "(" << go(static_cast<std::size_t>(n.left)) << ":" << (n.height - l.height) << "," << go(static_cast<std::size_t>(n.right)) << ":" << (n.height - r.height) << ")";
      return o.str();
    };
    return nodes.empty() ? ";" : go(nodes.size() - 1) + ";";
  }
  // Every cluster of two or more leaves and fewer than all, as sets of names: what two trees share when their topologies agree.
  std::set<std::set<std::string>> clusters() const {
    std::set<std::set<std::string>> out;
    for (const auto& n : nodes)
      if (n.members.size() >= 2 && n.members.size() < leaves.size()) {
        std::set<std::string> s;
        for (auto m : n.members) s.insert(leaves[m]);
        out.insert(s);
      }
    return out;
  }
};

// UPGMA: join the two nearest clusters at half their distance, the joined cluster's distance to another the mean over the pairs
// of their leaves.
inline Tree upgma(const std::vector<std::string>& names, const calx::linalg::Matrix& d) {
  Tree t;
  t.leaves = names;
  const std::size_t n = names.size();
  for (std::size_t i = 0; i < n; i++) t.nodes.push_back({-1, -1, 0, {i}});
  std::vector<std::size_t> active(n);
  for (std::size_t i = 0; i < n; i++) active[i] = i;
  const auto dist = [&](std::size_t a, std::size_t b) {
    double s = 0;
    for (auto x : t.nodes[a].members)
      for (auto y : t.nodes[b].members) s += d(x, y);
    return s / static_cast<double>(t.nodes[a].members.size() * t.nodes[b].members.size());
  };
  while (active.size() > 1) {
    double best = std::numeric_limits<double>::infinity();
    std::size_t bi = 0, bj = 1;
    for (std::size_t i = 0; i < active.size(); i++)
      for (std::size_t j = i + 1; j < active.size(); j++) {
        const double x = dist(active[i], active[j]);
        if (x < best - 1e-12) { best = x; bi = i; bj = j; }
      }
    Tree::Node m;
    m.left = static_cast<long>(active[bi]);
    m.right = static_cast<long>(active[bj]);
    m.height = best / 2;
    m.members = t.nodes[active[bi]].members;
    m.members.insert(m.members.end(), t.nodes[active[bj]].members.begin(), t.nodes[active[bj]].members.end());
    std::sort(m.members.begin(), m.members.end());
    t.nodes.push_back(m);
    active.erase(active.begin() + static_cast<long>(bj));
    active[bi] = t.nodes.size() - 1;
  }
  return t;
}

}  // namespace linguistics::languages
