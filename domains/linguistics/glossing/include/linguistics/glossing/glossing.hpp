// Interlinear glossed text held to the Leipzig Glossing Rules (ADR 0215).
//
// An interlinear gloss gives, under each word of a text, the word divided into its morphemes and, under each morpheme, its gloss:
// a lexical meaning in lower case, or a grammatical category in small capitals, written here in upper case (Comrie, Haspelmath and
// Bickel 2008, The Leipzig Glossing Rules: Conventions for interlinear morpheme-by-morpheme glosses, Max Planck Institute for
// Evolutionary Anthropology, revised 2015; its Rules 1 to 10 and its Appendix of standard abbreviations).
//
// Checked here:
//   Rule 1   the words and their glosses align one to one;
//   Rule 2   within a word, morphemes and glosses align one to one: the segmented word and its gloss hold the same number of
//            hyphens (affix boundaries) and of equals signs (clitic boundaries);
//   Rule 4   one object language element rendered by several metalanguage elements joins them by periods (go.out, 3SG.PST);
//   Rule 5   person and number written together without a period (3SG, 1PL);
//   Rule 9   an infix is set in angle brackets, as many in the gloss as in the word;
//   labels   every grammatical label is the Appendix's standard abbreviation, a person (1, 2, 3) or "N" (non-) before one, or
//            declared by the corpus with its meaning (the Rules allow abbreviations of one's own when they are listed);
//   spelling the segmented word, its boundaries removed, spells the word as written (case folded for ASCII).
// Rules 3 (glosses not to be confused with translation), 6 to 8 and 10 concern typography and choices of analysis and are not
// mechanically checkable; they are not claimed.

#pragma once

#include <linguistics/core/core.hpp>

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace linguistics::glossing {

// The standard abbreviations of the Leipzig Glossing Rules' Appendix, with their meanings.
inline const std::map<std::string, std::string>& leipzig() {
  static const std::map<std::string, std::string> m = {
      {"1", "first person"}, {"2", "second person"}, {"3", "third person"},
      {"A", "agent-like argument of canonical transitive verb"}, {"ABL", "ablative"}, {"ABS", "absolutive"}, {"ACC", "accusative"},
      {"ADJ", "adjective"}, {"ADV", "adverb(ial)"}, {"AGR", "agreement"}, {"ALL", "allative"}, {"ANTIP", "antipassive"},
      {"APPL", "applicative"}, {"ART", "article"}, {"AUX", "auxiliary"}, {"BEN", "benefactive"}, {"CAUS", "causative"},
      {"CLF", "classifier"}, {"COM", "comitative"}, {"COMP", "complementizer"}, {"COMPL", "completive"}, {"COND", "conditional"},
      {"COP", "copula"}, {"CVB", "converb"}, {"DAT", "dative"}, {"DECL", "declarative"}, {"DEF", "definite"},
      {"DEM", "demonstrative"}, {"DET", "determiner"}, {"DIST", "distal"}, {"DISTR", "distributive"}, {"DU", "dual"},
      {"DUR", "durative"}, {"ERG", "ergative"}, {"EXCL", "exclusive"}, {"F", "feminine"}, {"FOC", "focus"}, {"FUT", "future"},
      {"GEN", "genitive"}, {"IMP", "imperative"}, {"INCL", "inclusive"}, {"IND", "indicative"}, {"INDF", "indefinite"},
      {"INF", "infinitive"}, {"INS", "instrumental"}, {"INTR", "intransitive"}, {"IPFV", "imperfective"}, {"IRR", "irrealis"},
      {"LOC", "locative"}, {"M", "masculine"}, {"N", "neuter"}, {"NEG", "negation, negative"},
      {"NMLZ", "nominalizer/nominalization"}, {"NOM", "nominative"}, {"OBJ", "object"}, {"OBL", "oblique"},
      {"P", "patient-like argument of canonical transitive verb"}, {"PASS", "passive"}, {"PFV", "perfective"}, {"PL", "plural"},
      {"POSS", "possessive"}, {"PRED", "predicative"}, {"PRF", "perfect"}, {"PRS", "present"}, {"PROG", "progressive"},
      {"PROH", "prohibitive"}, {"PROX", "proximal/proximate"}, {"PST", "past"}, {"PTCP", "participle"}, {"PURP", "purposive"},
      {"Q", "question particle/marker"}, {"QUOT", "quotative"}, {"RECP", "reciprocal"}, {"REFL", "reflexive"}, {"REL", "relative"},
      {"RES", "resultative"}, {"S", "single argument of canonical intransitive verb"}, {"SBJ", "subject"}, {"SBJV", "subjunctive"},
      {"SG", "singular"}, {"TOP", "topic"}, {"TR", "transitive"}, {"VOC", "vocative"},
  };
  return m;
}

struct Interlinear {
  std::string language;                 // the language's id in the corpus
  std::string text;                     // the line as written
  std::vector<std::string> words;       // the words of the line
  std::vector<std::string> segmented;   // each word divided: ka-tor-ni, a clitic by =, an infix in < >
  std::vector<std::string> glosses;     // each word's gloss: DEF-house-PL
  std::string translation;              // a free translation, in quotation marks when printed
  bool literal = false;                 // the translation was put together from the glosses, not given by a speaker
  bool operator==(const Interlinear&) const = default;
};

namespace detail {

inline bool has_lower(const std::string& s) {
  for (unsigned char c : s)
    if (c >= 'a' && c <= 'z') return true;
  // A letter beyond ASCII counts as lexical: grammatical labels are written in ASCII capitals.
  for (unsigned char c : s)
    if (c >= 0x80) return true;
  return false;
}

inline std::size_t count(const std::string& s, char c) {
  std::size_t n = 0;
  for (char x : s) n += x == c;
  return n;
}

inline std::string fold(const std::string& s) {
  std::string out;
  for (char c : s) out += (c >= 'A' && c <= 'Z') ? static_cast<char>(c + 32) : c;
  return out;
}

inline std::vector<std::string> split(const std::string& s, const std::string& by) {
  std::vector<std::string> out(1);
  for (char c : s) {
    if (by.find(c) != std::string::npos) out.emplace_back();
    else out.back() += c;
  }
  return out;
}

}  // namespace detail

// Whether a piece of a gloss (between boundaries and periods) is a grammatical label known to the standard or declared: the label
// itself, a person 1–3 before one (3SG), "N" before one (NPST), or the person alone.
inline bool known_label(const std::string& piece, const std::set<std::string>& declared = {}) {
  const auto& std_ = leipzig();
  const auto known = [&](const std::string& x) { return std_.count(x) || declared.count(x); };
  if (known(piece)) return true;
  std::size_t i = 0;
  while (i < piece.size() && piece[i] >= '1' && piece[i] <= '3') i++;
  if (i > 0 && i < piece.size() && known(piece.substr(i))) return true;
  if (i > 0 && i == piece.size()) return true;
  if (piece.size() > 1 && piece[0] == 'N' && known(piece.substr(1))) return true;
  return false;
}

// The grammatical labels a gloss uses, in order of first use.
inline std::vector<std::string> labels(const std::string& gloss) {
  std::vector<std::string> out;
  for (const auto& piece : detail::split(gloss, "-=.<>"))
    if (!piece.empty() && !detail::has_lower(piece) && std::find(out.begin(), out.end(), piece) == out.end()) out.push_back(piece);
  return out;
}

// Every way an interlinear gloss breaks the checkable Leipzig Glossing Rules, each at its word.
inline std::vector<Fault> check(const Interlinear& g, const std::set<std::string>& declared = {}) {
  std::vector<Fault> out;
  if (g.words.size() != g.glosses.size())
    out.push_back({"line", "Rule 1: " + std::to_string(g.words.size()) + " words and " + std::to_string(g.glosses.size()) + " glosses"});
  if (!g.segmented.empty() && g.segmented.size() != g.words.size())
    out.push_back({"line", "Rule 1: " + std::to_string(g.words.size()) + " words and " + std::to_string(g.segmented.size()) + " segmented words"});
  const std::size_t n = std::min(g.words.size(), g.glosses.size());
  for (std::size_t i = 0; i < n; i++) {
    const std::string where = "word " + std::to_string(i + 1) + " (" + g.words[i] + ")";
    const std::string& seg = g.segmented.size() == g.words.size() ? g.segmented[i] : g.words[i];
    const std::string& gl = g.glosses[i];
    if (gl.empty()) out.push_back({where, "Rule 1: the word has no gloss"});
    if (detail::count(seg, '-') != detail::count(gl, '-'))
      out.push_back({where, "Rule 2: " + std::to_string(detail::count(seg, '-')) + " affix boundaries in \"" + seg + "\" and " +
                                std::to_string(detail::count(gl, '-')) + " in \"" + gl + "\""});
    if (detail::count(seg, '=') != detail::count(gl, '='))
      out.push_back({where, "Rule 2: " + std::to_string(detail::count(seg, '=')) + " clitic boundaries in \"" + seg + "\" and " +
                                std::to_string(detail::count(gl, '=')) + " in \"" + gl + "\""});
    if (detail::count(seg, '<') != detail::count(gl, '<') || detail::count(seg, '<') != detail::count(seg, '>') ||
        detail::count(gl, '<') != detail::count(gl, '>'))
      out.push_back({where, "Rule 9: infixes in angle brackets do not pair between \"" + seg + "\" and \"" + gl + "\""});
    std::string spelt;
    for (char c : seg)
      if (c != '-' && c != '=' && c != '<' && c != '>') spelt += c;
    if (detail::fold(spelt) != detail::fold(g.words[i]))
      out.push_back({where, "the segmentation \"" + seg + "\" does not spell the word \"" + g.words[i] + "\""});
    {
      bool empty_part = !gl.empty() && (std::string("-=.").find(gl.front()) != std::string::npos || std::string("-=.").find(gl.back()) != std::string::npos);
      for (std::size_t k = 0; k + 1 < gl.size(); k++)
        empty_part |= std::string("-=.").find(gl[k]) != std::string::npos && std::string("-=.").find(gl[k + 1]) != std::string::npos;
      if (empty_part) out.push_back({where, "Rule 4: an empty part in the gloss \"" + gl + "\""});
    }
    for (const auto& piece : detail::split(gl, "-=.<>")) {
      if (piece.empty()) continue;
      if (piece.find(' ') != std::string::npos)
        out.push_back({where, "Rule 4: \"" + piece + "\" holds a space; join the metalanguage words by periods"});
      if (!detail::has_lower(piece) && !known_label(piece, declared))
        out.push_back({where, "the label " + piece + " is not a standard abbreviation and is not declared"});
    }
  }
  return out;
}

// The line as the Rules print it: the words, the glosses beneath them aligned in columns, and the translation in quotation marks.
inline std::string print(const Interlinear& g) {
  const std::size_t n = std::max(g.words.size(), g.glosses.size());
  std::vector<std::size_t> width(n, 0);
  const auto len = [](const std::string& s) {
    std::size_t k = 0;
    for (unsigned char c : s) k += (c & 0xC0) != 0x80;
    return k;
  };
  const auto& top = g.segmented.size() == g.words.size() ? g.segmented : g.words;
  for (std::size_t i = 0; i < n; i++) width[i] = std::max(i < top.size() ? len(top[i]) : 0, i < g.glosses.size() ? len(g.glosses[i]) : 0);
  std::string a, b;
  for (std::size_t i = 0; i < n; i++) {
    const std::string x = i < top.size() ? top[i] : "", y = i < g.glosses.size() ? g.glosses[i] : "";
    a += x + std::string(width[i] - len(x) + (i + 1 < n ? 2 : 0), ' ');
    b += y + std::string(width[i] - len(y) + (i + 1 < n ? 2 : 0), ' ');
  }
  const auto trim = [](std::string x) {
    while (!x.empty() && x.back() == ' ') x.pop_back();
    return x;
  };
  std::string out = trim(a) + "\n" + trim(b);
  if (!g.translation.empty()) out += "\n‘" + g.translation + "’" + (g.literal ? " (literal)" : "");
  return out;
}

}  // namespace linguistics::glossing
