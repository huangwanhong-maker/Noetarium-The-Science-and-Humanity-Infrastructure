// The sounds of a language (ADR 0215): phonemes with their features after the International Phonetic Alphabet, orthographies that
// spell them, and phonotactics that say which sequences make syllables.
//
// PHONEMES. A phoneme is written by an IPA symbol (International Phonetic Association 2020, The International Phonetic Alphabet, the
// chart revised to 2020). Its features are looked up in the table below for the common symbols (pulmonic consonants by place,
// manner and voicing; affricates; vowels by height, backness and rounding), a modifier ː (long), ʰ (aspirated), ʷ (labialised) or ʲ
// (palatalised) after a known symbol keeping the base's features; a symbol the table lacks is declared with its features, as a
// created language may need. Features serve the checks, the drawing of an inventory and the sketch of a language's sound.
//
// ORTHOGRAPHY. An orthography maps graphemes (strings of characters) to sequences of phonemes; a text is read by the longest grapheme
// that matches at each place, left to right, and every character it cannot read is a fault at its place. Words are the runs between
// spaces and the declared punctuation. Case is folded when asked (ASCII and Latin-1 letters; other scripts are kept as written).
//
// PHONOTACTICS. Classes of phonemes (C, every consonant, and V, every vowel, unless declared otherwise; any other class declared) and
// syllable templates such as (C)V(N), a parenthesised class optional. A word is well formed when its phonemes divide into syllables
// each matching a template; the division is found by dynamic programming and is returned.

#pragma once

#include <linguistics/core/core.hpp>
#include <linguistics/materials/materials.hpp>

#include <algorithm>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace linguistics::languages {

struct Phoneme {
  std::string symbol;
  bool consonant = true;
  std::string place, manner;      // consonants
  bool voiced = false;            // consonants
  std::string height, backness;   // vowels
  bool rounded = false;           // vowels
  std::string modifiers;          // ː ʰ ʷ ʲ after a base
  bool declared = false;          // its features declared, not looked up
  bool operator==(const Phoneme&) const = default;
};

namespace detail {

struct Row {
  const char* symbol;
  bool consonant;
  const char* a;  // place or height
  const char* b;  // manner or backness
  bool c;         // voiced or rounded
};

// The IPA chart's pulmonic consonants, affricates in common use, and vowels.
inline const std::vector<Row>& ipa() {
  static const std::vector<Row> rows = {
      {"p", true, "bilabial", "plosive", false}, {"b", true, "bilabial", "plosive", true},
      {"t", true, "alveolar", "plosive", false}, {"d", true, "alveolar", "plosive", true},
      {"ʈ", true, "retroflex", "plosive", false}, {"ɖ", true, "retroflex", "plosive", true},
      {"c", true, "palatal", "plosive", false}, {"ɟ", true, "palatal", "plosive", true},
      {"k", true, "velar", "plosive", false}, {"ɡ", true, "velar", "plosive", true}, {"g", true, "velar", "plosive", true},
      {"q", true, "uvular", "plosive", false}, {"ɢ", true, "uvular", "plosive", true}, {"ʔ", true, "glottal", "plosive", false},
      {"m", true, "bilabial", "nasal", true}, {"ɱ", true, "labiodental", "nasal", true}, {"n", true, "alveolar", "nasal", true},
      {"ɳ", true, "retroflex", "nasal", true}, {"ɲ", true, "palatal", "nasal", true}, {"ŋ", true, "velar", "nasal", true},
      {"ɴ", true, "uvular", "nasal", true},
      {"ʙ", true, "bilabial", "trill", true}, {"r", true, "alveolar", "trill", true}, {"ʀ", true, "uvular", "trill", true},
      {"ⱱ", true, "labiodental", "tap", true}, {"ɾ", true, "alveolar", "tap", true}, {"ɽ", true, "retroflex", "tap", true},
      {"ɸ", true, "bilabial", "fricative", false}, {"β", true, "bilabial", "fricative", true},
      {"f", true, "labiodental", "fricative", false}, {"v", true, "labiodental", "fricative", true},
      {"θ", true, "dental", "fricative", false}, {"ð", true, "dental", "fricative", true},
      {"s", true, "alveolar", "fricative", false}, {"z", true, "alveolar", "fricative", true},
      {"ʃ", true, "postalveolar", "fricative", false}, {"ʒ", true, "postalveolar", "fricative", true},
      {"ʂ", true, "retroflex", "fricative", false}, {"ʐ", true, "retroflex", "fricative", true},
      {"ɕ", true, "alveolo-palatal", "fricative", false}, {"ʑ", true, "alveolo-palatal", "fricative", true},
      {"ç", true, "palatal", "fricative", false}, {"ʝ", true, "palatal", "fricative", true},
      {"x", true, "velar", "fricative", false}, {"ɣ", true, "velar", "fricative", true},
      {"χ", true, "uvular", "fricative", false}, {"ʁ", true, "uvular", "fricative", true},
      {"ħ", true, "pharyngeal", "fricative", false}, {"ʕ", true, "pharyngeal", "fricative", true},
      {"h", true, "glottal", "fricative", false}, {"ɦ", true, "glottal", "fricative", true},
      {"ɬ", true, "alveolar", "lateral fricative", false}, {"ɮ", true, "alveolar", "lateral fricative", true},
      {"ʋ", true, "labiodental", "approximant", true}, {"ɹ", true, "alveolar", "approximant", true},
      {"ɻ", true, "retroflex", "approximant", true}, {"j", true, "palatal", "approximant", true},
      {"ɰ", true, "velar", "approximant", true}, {"w", true, "labial-velar", "approximant", true},
      {"l", true, "alveolar", "lateral approximant", true}, {"ɭ", true, "retroflex", "lateral approximant", true},
      {"ʎ", true, "palatal", "lateral approximant", true}, {"ʟ", true, "velar", "lateral approximant", true},
      {"ts", true, "alveolar", "affricate", false}, {"dz", true, "alveolar", "affricate", true},
      {"tʃ", true, "postalveolar", "affricate", false}, {"dʒ", true, "postalveolar", "affricate", true},
      {"tɕ", true, "alveolo-palatal", "affricate", false}, {"dʑ", true, "alveolo-palatal", "affricate", true},
      {"ʈʂ", true, "retroflex", "affricate", false}, {"ɖʐ", true, "retroflex", "affricate", true},
      {"i", false, "close", "front", false}, {"y", false, "close", "front", true}, {"ɨ", false, "close", "central", false},
      {"ʉ", false, "close", "central", true}, {"ɯ", false, "close", "back", false}, {"u", false, "close", "back", true},
      {"ɪ", false, "near-close", "front", false}, {"ʏ", false, "near-close", "front", true}, {"ʊ", false, "near-close", "back", true},
      {"e", false, "close-mid", "front", false}, {"ø", false, "close-mid", "front", true}, {"ɘ", false, "close-mid", "central", false},
      {"ɵ", false, "close-mid", "central", true}, {"ɤ", false, "close-mid", "back", false}, {"o", false, "close-mid", "back", true},
      {"ə", false, "mid", "central", false},
      {"ɛ", false, "open-mid", "front", false}, {"œ", false, "open-mid", "front", true}, {"ɜ", false, "open-mid", "central", false},
      {"ɞ", false, "open-mid", "central", true}, {"ʌ", false, "open-mid", "back", false}, {"ɔ", false, "open-mid", "back", true},
      {"æ", false, "near-open", "front", false}, {"ɐ", false, "near-open", "central", false},
      {"a", false, "open", "front", false}, {"ɶ", false, "open", "front", true}, {"ɑ", false, "open", "back", false},
      {"ɒ", false, "open", "back", true},
  };
  return rows;
}

inline const std::vector<std::string>& modifier_marks() {
  static const std::vector<std::string> m = {"ː", "ʰ", "ʷ", "ʲ"};
  return m;
}

}  // namespace detail

// The phoneme a symbol writes, its features looked up (a base followed by modifiers keeps the base's); nothing when unknown.
inline std::optional<Phoneme> lookup(const std::string& symbol) {
  std::string base = symbol, mods;
  for (bool stripped = true; stripped && !base.empty();) {
    stripped = false;
    for (const auto& m : detail::modifier_marks())
      if (base.size() > m.size() && base.compare(base.size() - m.size(), m.size(), m) == 0) {
        mods = m + mods;
        base.erase(base.size() - m.size());
        stripped = true;
      }
  }
  for (const auto& r : detail::ipa())
    if (base == r.symbol) {
      Phoneme p;
      p.symbol = symbol;
      p.consonant = r.consonant;
      if (r.consonant) { p.place = r.a; p.manner = r.b; p.voiced = r.c; }
      else { p.height = r.a; p.backness = r.b; p.rounded = r.c; }
      p.modifiers = mods;
      return p;
    }
  return std::nullopt;
}

inline const std::vector<std::string>& places() {
  static const std::vector<std::string> v = {"bilabial", "labiodental", "dental", "alveolar", "postalveolar", "retroflex", "alveolo-palatal", "palatal", "labial-velar", "velar", "uvular", "pharyngeal", "glottal"};
  return v;
}
inline const std::vector<std::string>& manners() {
  static const std::vector<std::string> v = {"plosive", "affricate", "nasal", "trill", "tap", "fricative", "lateral fricative", "approximant", "lateral approximant"};
  return v;
}
inline const std::vector<std::string>& heights() {
  static const std::vector<std::string> v = {"close", "near-close", "close-mid", "mid", "open-mid", "near-open", "open"};
  return v;
}
inline const std::vector<std::string>& backnesses() {
  static const std::vector<std::string> v = {"front", "central", "back"};
  return v;
}

// Every way a declared phoneme fails: a symbol unknown and undeclared, or a feature no chart names.
inline std::vector<Fault> phoneme_faults(const Phoneme& p, const std::string& where) {
  std::vector<Fault> out;
  if (p.symbol.empty()) out.push_back({where, "a phoneme has no symbol"});
  if (!p.declared && !lookup(p.symbol)) out.push_back({where, "the symbol /" + p.symbol + "/ is not in the IPA table; declare its features"});
  if (p.declared) {
    const auto in = [](const std::vector<std::string>& v, const std::string& x) { return std::find(v.begin(), v.end(), x) != v.end(); };
    if (p.consonant && (!in(places(), p.place) || !in(manners(), p.manner))) out.push_back({where, "/" + p.symbol + "/ declares a place or manner the chart does not name"});
    if (!p.consonant && (!in(heights(), p.height) || !in(backnesses(), p.backness))) out.push_back({where, "/" + p.symbol + "/ declares a height or backness the chart does not name"});
  }
  return out;
}

// ---- orthography --------------------------------------------------------------------------------------------------------------

struct Grapheme {
  std::string grapheme;
  std::vector<std::string> phonemes;  // the phonemes it writes, in order (may be empty: a silent letter)
  bool operator==(const Grapheme&) const = default;
};

struct Orthography {
  std::vector<Grapheme> graphemes;
  bool fold_case = false;
  std::string punctuation = ".,;:!?\"()[]«»“”‘’…—–¿¡。，、！？：；（）「」";
  bool empty() const { return graphemes.empty(); }
};

namespace detail {
inline std::uint32_t fold(std::uint32_t c) {
  if (c >= 'A' && c <= 'Z') return c + 32;
  if (c >= 0xC0 && c <= 0xDE && c != 0xD7) return c + 32;  // Latin-1 capitals
  return c;
}
inline std::vector<std::uint32_t> cps(const std::string& s) {
  auto v = materials::code_points(s);
  return v ? *v : std::vector<std::uint32_t>{};
}
}  // namespace detail

struct Token {
  std::string text;
  std::uint64_t begin = 0, end = 0;  // code points in the text
};

// The words of a text: runs between white space and the orthography's punctuation, with where each stands (code points).
inline std::vector<Token> words(const std::string& text, const std::string& punctuation = Orthography{}.punctuation) {
  const auto t = detail::cps(text), p = detail::cps(punctuation);
  const std::set<std::uint32_t> stop(p.begin(), p.end());
  std::vector<Token> out;
  std::size_t i = 0;
  while (i < t.size()) {
    const auto c = t[i];
    if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == 0x3000 || stop.count(c)) { i++; continue; }
    std::size_t j = i;
    while (j < t.size() && !(t[j] == ' ' || t[j] == '\t' || t[j] == '\n' || t[j] == '\r' || t[j] == 0x3000 || stop.count(t[j]))) j++;
    out.push_back({materials::slice(t, i, j), i, j});
    i = j;
  }
  return out;
}

struct Transcription {
  std::vector<std::string> phonemes;
  std::vector<Fault> faults;  // characters no grapheme reads, each at its place
};

// A word read into phonemes by the longest grapheme matching at each place.
inline Transcription transcribe(const Orthography& o, const std::string& word, std::uint64_t offset = 0) {
  Transcription out;
  auto w = detail::cps(word);
  if (o.fold_case) for (auto& c : w) c = detail::fold(c);
  std::vector<std::vector<std::uint32_t>> gs;
  for (const auto& g : o.graphemes) {
    auto v = detail::cps(g.grapheme);
    if (o.fold_case) for (auto& c : v) c = detail::fold(c);
    gs.push_back(v);
  }
  std::size_t i = 0;
  while (i < w.size()) {
    std::size_t best = 0, which = 0;
    for (std::size_t k = 0; k < gs.size(); k++) {
      const auto& g = gs[k];
      if (g.size() > best && i + g.size() <= w.size() && std::equal(g.begin(), g.end(), w.begin() + static_cast<long>(i))) { best = g.size(); which = k; }
    }
    if (!best) {
      out.faults.push_back({"character " + std::to_string(offset + i), "no grapheme reads \"" + materials::slice(w, i, i + 1) + "\""});
      i++;
      continue;
    }
    for (const auto& ph : o.graphemes[which].phonemes) out.phonemes.push_back(ph);
    i += best;
  }
  return out;
}

// Phonemes spelt back by the orthography: for each phoneme sequence, the first grapheme that writes it, longest first; nothing when
// some phoneme has no grapheme.
inline std::optional<std::string> spell(const Orthography& o, const std::vector<std::string>& phonemes) {
  std::string out;
  std::size_t i = 0;
  while (i < phonemes.size()) {
    std::size_t best = 0;
    const Grapheme* g = nullptr;
    for (const auto& x : o.graphemes) {
      const auto n = x.phonemes.size();
      if (n > best && i + n <= phonemes.size() && std::equal(x.phonemes.begin(), x.phonemes.end(), phonemes.begin() + static_cast<long>(i))) { best = n; g = &x; }
    }
    if (!g) return std::nullopt;
    out += g->grapheme;
    i += best;
  }
  return out;
}

// Whether every phoneme has exactly one grapheme and every grapheme writes one phoneme (an orthography that spells back exactly).
inline bool one_to_one(const Orthography& o) {
  std::map<std::string, int> seen;
  for (const auto& g : o.graphemes) {
    if (g.phonemes.size() != 1) return false;
    if (++seen[g.phonemes[0]] > 1) return false;
  }
  return true;
}

// ---- phonotactics -----------------------------------------------------------------------------------------------------------------

struct Phonotactics {
  std::map<std::string, std::vector<std::string>> classes;  // declared classes; C and V supplied from the inventory when absent
  std::vector<std::string> syllables;                       // templates such as "(C)V(N)"
  bool empty() const { return syllables.empty(); }
};

struct Slot {
  std::string klass;
  bool optional = false;
};

// A template read into slots; a class name is a run of letters (and digits) after the first, so "CVN" is three slots.
inline std::optional<std::vector<Slot>> read_template(const std::string& t, const std::map<std::string, std::vector<std::string>>& classes) {
  std::vector<Slot> out;
  std::size_t i = 0;
  while (i < t.size()) {
    bool opt = false;
    if (t[i] == '(') { opt = true; i++; }
    // the longest class name at i
    std::size_t best = 0;
    for (const auto& [name, _] : classes)
      if (name.size() > best && t.compare(i, name.size(), name) == 0) best = name.size();
    if (!best) return std::nullopt;
    out.push_back({t.substr(i, best), opt});
    i += best;
    if (opt) {
      if (i >= t.size() || t[i] != ')') return std::nullopt;
      i++;
    }
  }
  return out;
}

// The classes with C and V filled in from an inventory where they are not declared.
inline std::map<std::string, std::vector<std::string>> classes_of(const Phonotactics& pt, const std::vector<Phoneme>& inventory) {
  auto cl = pt.classes;
  if (!cl.count("C")) for (const auto& p : inventory) if (p.consonant) cl["C"].push_back(p.symbol);
  if (!cl.count("V")) for (const auto& p : inventory) if (!p.consonant) cl["V"].push_back(p.symbol);
  return cl;
}

// The division of a word's phonemes into syllables matching the templates (each syllable as [begin, end)), or nothing.
inline std::optional<std::vector<std::pair<std::size_t, std::size_t>>> syllabify(const Phonotactics& pt, const std::vector<Phoneme>& inventory,
                                                                                const std::vector<std::string>& word) {
  const auto cl = classes_of(pt, inventory);
  std::vector<std::vector<Slot>> templates;
  for (const auto& t : pt.syllables)
    if (auto s = read_template(t, cl)) templates.push_back(*s);
  const auto member = [&](const std::string& k, const std::string& ph) {
    const auto it = cl.find(k);
    return it != cl.end() && std::find(it->second.begin(), it->second.end(), ph) != it->second.end();
  };
  // ends[i]: the lengths a template matches from position i (each slot optional or one phoneme of its class).
  const std::size_t n = word.size();
  std::vector<std::vector<std::size_t>> ends(n + 1);
  for (std::size_t i = 0; i < n; i++)
    for (const auto& tpl : templates) {
      std::set<std::size_t> at = {i};
      for (const auto& slot : tpl) {
        std::set<std::size_t> next;
        for (std::size_t j : at) {
          if (slot.optional) next.insert(j);
          if (j < n && member(slot.klass, word[j])) next.insert(j + 1);
        }
        at = next;
      }
      for (std::size_t j : at)
        if (j > i) ends[i].push_back(j);
    }
  std::vector<long> back(n + 1, -2);
  back[0] = -1;
  for (std::size_t i = 0; i < n; i++)
    if (back[i] != -2)
      for (std::size_t j : ends[i])
        if (back[j] == -2) back[j] = static_cast<long>(i);
  if (back[n] == -2) return std::nullopt;
  std::vector<std::pair<std::size_t, std::size_t>> out;
  for (long j = static_cast<long>(n); j > 0; j = back[static_cast<std::size_t>(j)]) out.insert(out.begin(), {static_cast<std::size_t>(back[static_cast<std::size_t>(j)]), static_cast<std::size_t>(j)});
  return out;
}

}  // namespace linguistics::languages
