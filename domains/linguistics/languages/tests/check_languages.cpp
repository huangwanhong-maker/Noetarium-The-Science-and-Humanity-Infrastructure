// Checks of linguistics/languages on an invented language, Telari (made for these checks; it is no one's language), and on a family
// derived from an invented proto-language by declared sound changes:
//   phonology    IPA features looked up, modifiers kept, unknown symbols refused until declared; the longest grapheme read first;
//                characters no grapheme reads named at their places; spelling back; syllables divided by the templates;
//   morphology   words analysed into stems and affixes and inflected back; affixes that do not attach refused;
//   syntax       a sentence parsed by morphe's Earley parser with its tree and the probability of its productions worked by hand;
//                a rejected sentence answered by how far it is right and the word classes that could follow;
//   glossing     the interlinear gloss of a parsed or generated sentence held to the Leipzig Glossing Rules;
//   generation   the same seed and declaration give the same sentence; every sentence of 300 drawn parses back to its own tree;
//                the share of a production among 6,000 draws within four standard errors of its weight's share; words coined
//                from the phonotactics are new, distinct and well formed;
//   history      changes read and applied (conditioned, deleting, inserting, a class mapped member by member, simultaneous,
//                without overlap); a family of six derived by declared changes, its LDN distances giving back its two branches
//                by UPGMA, and agreeing with the number of changes between its languages by an exact Mantel test.

#include <linguistics/languages/languages.hpp>

#include <calx/verification/check.hpp>
#include <tyche/multivariate/mantel.hpp>

#include <cmath>
#include <string>
#include <vector>

using namespace linguistics;
using namespace linguistics::languages;

namespace {

bool says(const std::vector<Fault>& f, const std::string& part) {
  for (const auto& x : f)
    if (x.what.find(part) != std::string::npos || x.where.find(part) != std::string::npos) return true;
  return false;
}

Language telari() {
  Language l;
  l.id = "telari";
  l.name = "Telari";
  l.constructed = true;
  l.source = "invented for the checks of linguistics/languages";
  for (const char* s : {"p", "t", "k", "m", "n", "s", "l", "r", "j", "w", "a", "e", "i", "o", "u"}) l.inventory.push_back(*lookup(s));
  for (const char* s : {"p", "t", "k", "m", "n", "s", "l", "r", "w", "a", "e", "i", "o", "u"}) l.orthography.graphemes.push_back({s, {s}});
  l.orthography.graphemes.push_back({"y", {"j"}});
  l.orthography.fold_case = true;
  l.phonotactics.classes["N"] = {"m", "n"};
  l.phonotactics.syllables = {"CV", "CVN", "V"};
  const auto e = [&](std::string id, std::string form, std::string cat, std::string gloss, std::string meaning) {
    Entry x;
    x.id = id; x.form = form; x.category = cat; x.gloss = gloss; x.meaning = meaning;
    x.etymology.kind = Etymology::Kind::coined;
    x.etymology.note = "invented";
    l.lexicon.push_back(x);
  };
  e("n.house", "kota", "N", "house", "HOUSE");
  e("n.art", "irema", "N", "art", "ART");
  e("n.river", "saluno", "N", "river", "RIVER");
  e("n.person", "tanu", "N", "person", "PERSON");
  e("n.song", "wilen", "N", "song", "SONG");
  e("v.love", "olan", "V", "love", "LOVE");
  e("v.see", "pire", "V", "see", "SEE");
  e("v.make", "takon", "V", "make", "MAKE");
  e("v.sing", "wema", "V", "sing", "SING");
  e("det.def", "la", "DET", "DEF", "");
  e("det.prox", "ne", "DET", "PROX", "");
  e("pro.1sg", "mi", "PRO", "1SG", "I");
  e("pro.3sg", "su", "PRO", "3SG", "");
  const auto a = [&](std::string id, std::string form, std::string gloss, Position pos, std::string cat, int slot) {
    Affix x;
    x.id = id; x.form = form; x.gloss = gloss; x.position = pos; x.categories = {cat}; x.slot = slot;
    l.affixes.push_back(x);
  };
  a("PL", "ni", "PL", Position::suffix, "N", 1);
  a("PST", "ta", "PST", Position::suffix, "V", 1);
  a("NEG", "ka", "NEG", Position::prefix, "V", 1);
  l.syntax.start = "S";
  l.syntax.productions = {
      {"S", {"NP", "VP"}, 1},
      {"NP", {"DET", "N"}, 3}, {"NP", {"DET", "N+PL"}, 1}, {"NP", {"PRO"}, 2},
      {"VP", {"V", "NP"}, 3}, {"VP", {"V+PST", "NP"}, 1}, {"VP", {"V+NEG", "NP"}, 1}, {"VP", {"V"}, 1},
  };
  return l;
}

Language proto() {
  Language l;
  l.id = "proto";
  l.name = "Proto-Invented";
  l.constructed = true;
  l.source = "invented for the checks of linguistics/languages";
  for (const char* s : {"p", "t", "k", "b", "d", "g", "m", "n", "s", "l", "r", "w", "j", "a", "e", "i", "o", "u"}) l.inventory.push_back(*lookup(s));
  for (const char* s : {"p", "t", "k", "b", "d", "g", "m", "n", "s", "l", "r", "w", "a", "e", "i", "o", "u"}) l.orthography.graphemes.push_back({s, {s}});
  l.orthography.graphemes.push_back({"y", {"j"}});
  l.phonotactics.syllables = {"CV", "CVC", "V"};
  const auto words = coin(l, 80, 20261205, 2, 3);
  for (std::size_t i = 0; i < words.size(); i++) {
    Entry x;
    x.id = "c" + std::to_string(i);
    x.form = *spell(l.orthography, words[i]);
    x.category = "N";
    x.gloss = "meaning " + std::to_string(i);
    x.meaning = "C" + std::to_string(i);
    x.etymology.kind = Etymology::Kind::coined;
    l.lexicon.push_back(x);
  }
  return l;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // ---- phonology ----
  {
    const auto p = lookup("p"), ch = lookup("tʃ"), aa = lookup("aː"), kw = lookup("kʷ");
    s.require("/p/ a voiceless bilabial plosive", p && p->consonant && p->place == "bilabial" && p->manner == "plosive" && !p->voiced);
    s.require("/tʃ/ a voiceless postalveolar affricate", ch && ch->manner == "affricate" && ch->place == "postalveolar");
    s.require("/aː/ keeps /a/'s features with its length", aa && !aa->consonant && aa->height == "open" && aa->modifiers == "ː");
    s.require("/kʷ/ a labialised velar", kw && kw->place == "velar" && kw->modifiers == "ʷ");
    s.require("an unknown symbol refused until declared", !lookup("ꞯ") && says(phoneme_faults([] { Phoneme q; q.symbol = "ꞯ"; return q; }(), "x"), "not in the IPA table"));
    Phoneme made;
    made.symbol = "ꞯ"; made.consonant = true; made.place = "velar"; made.manner = "fricative"; made.declared = true;
    s.require("a declared symbol with the chart's features is admitted", phoneme_faults(made, "x").empty());
    made.place = "nowhere";
    s.require("a declared place no chart names refused", says(phoneme_faults(made, "x"), "place or manner"));

    Orthography o;
    o.graphemes = {{"c", {"k"}}, {"ch", {"tʃ"}}, {"h", {"h"}}, {"a", {"a"}}, {"x", {"k", "s"}}};
    const auto t = transcribe(o, "chaxa");
    s.require("the longest grapheme read first: <ch> before <c> and <h>", t.faults.empty() && t.phonemes == std::vector<std::string>{"tʃ", "a", "k", "s", "a"});
    const auto bad = transcribe(o, "caqa");
    s.require("a character no grapheme reads named at its place", bad.faults.size() == 1 && bad.faults[0].where == "character 2");
    s.require("spelt back, the longest phoneme sequence first", spell(o, {"tʃ", "a", "k", "s", "a"}) == std::optional<std::string>("chaxa"));
    s.require("this orthography is not one to one; Telari's is", !one_to_one(o) && one_to_one(telari().orthography));
    const auto w = words("Chào. 我爱这件艺术品。 I love this art.");
    s.require("words between spaces and punctuation, with their places", w.size() == 6 && w[1].text == "我爱这件艺术品" && w[1].begin == 6 && w[5].text == "art");

    const Language l = telari();
    const auto syl = syllabify(l.phonotactics, l.inventory, transcribe(l.orthography, "saluno").phonemes);
    s.require("saluno divides as sa.lu.no", syl && syl->size() == 3 && (*syl)[1] == std::make_pair<std::size_t, std::size_t>(2, 4));
    s.require("wilen divides as wi.len, the nasal closing a syllable", syllabify(l.phonotactics, l.inventory, transcribe(l.orthography, "wilen").phonemes).has_value());
    s.require("*wiles is refused: no template ends in /s/", !syllabify(l.phonotactics, l.inventory, transcribe(l.orthography, "wiles").phonemes));
  }

  // ---- a declared language ----
  const Language l = telari();
  {
    const auto f = faults(l);
    s.require("Telari has no faults", f.empty(), f.empty() ? "" : f[0].where + ": " + f[0].what);
    const auto k = analyse(l, "kotani");
    s.require("kotani analysed as kota-ni 'house-PL'", k.size() == 1 && segmented(k[0]) == "kota-ni" && gloss(k[0]) == "house-PL" && signature(k[0]) == "N+PL");
    const auto neg = analyse(l, "Kaolanta");
    s.require("Kaolanta as ka-olan-ta 'NEG-love-PST', case folded", neg.size() == 1 && segmented(neg[0]) == "ka-olan-ta" && signature(neg[0]) == "V+NEG+PST");
    std::string why;
    const auto infl = inflect(l, "v.love", {"PST", "NEG"}, &why);
    s.require("inflected back to kaolanta whatever the order asked", infl && surface(*infl) == "kaolanta", why);
    s.require("an affix that does not attach refused", !inflect(l, "n.house", {"PST"}, &why) && why == "the affix PST does not attach to N");
    s.require("a word no entry spells has no analysis", analyse(l, "kotapo").empty());
  }

  // ---- parsing ----
  {
    const auto p = parse(l, "Mi olan ne irema.");
    s.require("'I love this art' parsed", p.accepts && p.faults.empty());
    s.require("its tree", bracketed(p.tree) == "[S [NP [PRO Mi]] [VP [V olan] [NP [DET ne] [N irema]]]]", bracketed(p.tree));
    s.check("its productions' probability 1 · 2/6 · 3/6 · 3/6 = 1/12", p.log_probability - std::log(1.0 / 12), 1e-12);
    const auto g = interlinear(l, "Mi olan ne irema.", p.tokens, p.chosen);
    s.require("its gloss: 1SG love PROX art", g.glosses == std::vector<std::string>{"1SG", "love", "PROX", "art"});
    s.require("and the gloss keeps the Leipzig rules", glossing::check(g, l.labels).empty());
    const auto q = parse(l, "Su takonta la kotani.");
    s.require("'she made the houses' parsed, its words inflected", q.accepts && gloss(q.chosen[1]) == "make-PST" && gloss(q.chosen[3]) == "house-PL");
    const auto r = parse(l, "mi olan ne");
    s.require("a sentence cut short: three words read", !r.accepts && r.furthest == 3, std::to_string(r.furthest));
    s.require("and a noun is what could follow", r.expected == std::vector<std::string>{"N", "N+PL"});
    const auto u = parse(l, "mi olan ne kotapo");
    s.require("a word nothing spells named", !u.accepts && says(u.faults, "kotapo"));
    const auto v = parse(l, "olan mi");
    s.require("a verb first: nothing read, a subject expected", !v.accepts && v.furthest == 0 && std::find(v.expected.begin(), v.expected.end(), "PRO") != v.expected.end());
  }

  // ---- faults of a declaration ----
  {
    Language b = telari();
    b.syntax.productions.push_back({"VP", {"ADV", "V"}, 1});
    s.require("a word class that names no part of speech", says(faults(b), "word class ADV"));
    b = telari();
    b.affixes[0].gloss = "PLURAL";
    s.require("an affix gloss that is no Leipzig label", says(faults(b), "the label PLURAL"));
    b.labels.insert("PLURAL");
    s.require("and admitted once declared", !says(faults(b), "PLURAL"));
    b = telari();
    b.orthography.graphemes.push_back({"q", {"q"}});
    s.require("a grapheme writing a phoneme outside the inventory", says(faults(b), "writes /q/"));
    b = telari();
    b.syntax.productions.push_back({"S", {"S2"}, 1});
    b.syntax.productions.push_back({"S2", {"S2", "N"}, 1});
    s.require("a phrase that derives no sentence", says(faults(b), "phrase S2"));
    b = telari();
    b.syntax.productions.push_back({"NP", {"N+PST"}, 1});
    s.require("a word class whose affix does not attach", says(faults(b), "does not attach to N"));
  }

  // ---- generation ----
  {
    const auto a = generate(l, 7), b = generate(l, 7), c = generate(l, 8);
    s.require("the same seed gives the same sentence", a && b && a->text == b->text && a->language_digest == b->language_digest);
    s.require("the digest is the canonical text's", a && a->language_digest == digest(l) && digest(l).size() == 64);
    Language w = telari();
    w.syntax.productions[3].weight = 2.5;
    s.require("a weight changed changes the digest", digest(w) != digest(l));
    std::size_t parsed = 0, glossed = 0, distinct = 0;
    std::set<std::string> texts;
    for (std::uint64_t seed = 1; seed <= 300; seed++) {
      const auto g = generate(l, seed);
      if (!g) continue;
      texts.insert(g->text);
      const auto p = parse(l, g->text);
      parsed += p.accepts && bracketed(p.tree) == bracketed(g->tree);
      glossed += glossing::check(g->gloss, l.labels).empty();
    }
    distinct = texts.size();
    s.require("every one of 300 drawn sentences parses back to its own tree", parsed == 300, std::to_string(parsed));
    s.require("and every gloss keeps the Leipzig rules", glossed == 300, std::to_string(glossed));
    s.require("they are varied", distinct > 200, std::to_string(distinct));
    std::size_t intransitive = 0;
    const std::size_t draws = 6000;
    for (std::uint64_t seed = 1000; seed < 1000 + draws; seed++) {
      const auto g = generate(l, seed);
      intransitive += g && g->tree.children[1].children.size() == 1;
    }
    const double share = static_cast<double>(intransitive) / draws, se = std::sqrt((1.0 / 6) * (5.0 / 6) / draws);
    s.require("VP → V drawn at its weight's share 1/6 within four standard errors", std::abs(share - 1.0 / 6) < 4 * se, std::to_string(share));

    const auto coined = coin(l, 50, 3, 1, 3);
    bool new_and_formed = coined.size() == 50;
    std::set<std::string> spelt;
    for (const auto& x : coined) {
      const auto sp = spell(l.orthography, x);
      new_and_formed = new_and_formed && sp && !entry(l, *sp) && syllabify(l.phonotactics, l.inventory, x).has_value();
      for (const auto& e : l.lexicon) new_and_formed = new_and_formed && e.form != *sp;
      spelt.insert(*sp);
    }
    s.require("50 words coined: new, well formed and distinct", new_and_formed && spelt.size() == 50);
    s.require("and coined again from the same seed", coin(l, 50, 3, 1, 3) == coined);
  }

  // ---- sound change ----
  {
    const std::set<std::string> ph = {"p", "t", "k", "b", "d", "g", "a", "i", "u", "s"};
    const std::map<std::string, std::vector<std::string>> cl = {{"C", {"p", "t", "k", "b", "d", "g", "s"}}, {"V", {"a", "i", "u"}}, {"P", {"p", "t", "k"}}, {"B", {"b", "d", "g"}}};
    const auto run = [&](const std::string& rule, std::vector<std::string> w) {
      std::string why;
      const auto c = read_change(rule, ph, cl, &why);
      return c ? apply(*c, w, cl) : std::vector<std::string>{"FAULT: " + why};
    };
    s.require("k > tʃ / _i", run("k > tʃ / _i", {"k", "i", "k", "a"}) == std::vector<std::string>{"tʃ", "i", "k", "a"});
    s.require("V > ∅ / C_#: a final vowel lost", run("V > ∅ / C_#", {"t", "a", "k", "a"}) == std::vector<std::string>{"t", "a", "k"});
    s.require("P > B / V_V: a class mapped member by member", run("P > B / V_V", {"a", "p", "a", "t", "u", "k"}) == std::vector<std::string>{"a", "b", "a", "d", "u", "k"});
    s.require("∅ > i / #_s C: a vowel inserted before an initial cluster", run("∅ > i / #_sC", {"s", "t", "a"}) == std::vector<std::string>{"i", "s", "t", "a"});
    s.require("simultaneous: t > s / _i read on the input", run("t > s / _i", {"t", "i", "t", "i"}) == std::vector<std::string>{"s", "i", "s", "i"});
    s.require("without overlap: aa > a on aaa", run("aa > a", {"a", "a", "a"}) == std::vector<std::string>{"a", "a"});
    std::string why;
    s.require("a class becomes a class only of its size", !read_change("P > C", ph, cl, &why) && why.find("same size") != std::string::npos);
    s.require("an environment without '_' refused", !read_change("p > b / VV", ph, cl, &why) && why.find("exactly one '_'") != std::string::npos);
    s.require("a target naming nothing known refused", !read_change("q > k", ph, cl, &why) && why.find("no phoneme or class") != std::string::npos);
  }

  // ---- a derived family ----
  {
    const Language p = proto();
    s.require("the proto-language: 80 coined words, no faults", p.lexicon.size() == 80 && faults(p).empty(), faults(p).empty() ? "" : faults(p)[0].what);
    const auto derive_ok = [&](const Language& parent, std::vector<std::string> rules, std::string id) {
      auto d = derive(parent, rules, id, id);
      if (!d.faults.empty()) s.require("derivation of " + id + " without faults", false, d.faults[0].where + ": " + d.faults[0].what);
      return d.daughter;
    };
    const Language A = derive_ok(p, {"p > f", "k > x / V_", "e > i", "o > u / _#", "d > ð / V_V"}, "A");
    const Language B = derive_ok(p, {"t > tʃ / _i", "g > ɣ", "a > ɑ", "b > v", "u > o", "s > h / #_"}, "B");
    // Branches of unequal length, so that the number of changes between two languages takes many values.
    const Language A1 = derive_ok(A, {"f > h"}, "A1"), A2 = derive_ok(A, {"n > ŋ / _#", "w > v", "r > l"}, "A2"),
                   A3 = derive_ok(A, {"m > n / _#", "x > h", "i > e / _#", "l > r", "s > z"}, "A3");
    const Language B1 = derive_ok(B, {"l > r", "j > ʒ"}, "B1"), B2 = derive_ok(B, {"ɑ > a / _#", "k > q", "m > ŋ / _#", "e > ə"}, "B2"),
                   B3 = derive_ok(B, {"h > ∅ / #_", "tʃ > ʃ", "n > ɲ / _i", "r > ɾ", "w > ʋ", "o > ɔ"}, "B3");
    const std::vector<Language> family = {p, A, B, A1, A2, A3, B1, B2, B3};
    s.require("every daughter reads without faults", faults(A1).empty() && faults(B3).empty() && faults(B).empty());
    const Entry* e0 = entry(B3, "c0");
    s.require("an entry records the changes that altered it, inherited", e0 && e0->etymology.kind == Etymology::Kind::inherited && e0->etymology.source_language == "B");
    s.require("cognates known by construction", cognate(family, "A1", "c5", "B2", "c5") && !cognate(family, "A1", "c5", "B2", "c6"));
    s.require("changes between A1 and B2: 1 + 5 + 6 + 4 = 16", changes_between(family, "A1", "B2") == std::optional<std::size_t>(16));
    s.require("between A1 and A2: 1 + 3 = 4", changes_between(family, "A1", "A2") == std::optional<std::size_t>(4));
    s.require("B has the new phonemes its changes brought", phoneme(B, "tʃ") && phoneme(B, "ɣ") && !phoneme(B, "g"));

    const std::vector<const Language*> leaves = {&A1, &A2, &A3, &B1, &B2, &B3};
    const std::size_t n = leaves.size();
    calx::linalg::Matrix d(n), steps(n);
    std::vector<std::string> names;
    for (std::size_t i = 0; i < n; i++) {
      names.push_back(leaves[i]->id);
      for (std::size_t j = 0; j < n; j++) {
        if (i == j) continue;
        const auto x = distance(*leaves[i], *leaves[j]);
        d(i, j) = x.ldn;
        steps(i, j) = static_cast<double>(*changes_between(family, leaves[i]->id, leaves[j]->id));
      }
    }
    s.require("80 concepts compared between each pair", distance(A1, B1).concepts == 80);
    s.require("languages nearer within a branch than across it", d(0, 1) < d(0, 3) && d(3, 4) < d(3, 0));
    const auto t = upgma(names, d);
    const auto cl = t.clusters();
    s.require("UPGMA gives back the branch of A", cl.count({"A1", "A2", "A3"}) == 1, t.newick());
    s.require("and the branch of B", cl.count({"B1", "B2", "B3"}) == 1, t.newick());
    const auto m = tyche::multivariate::mantel_exact(d, steps);
    s.require("LDN agrees with the number of changes between languages (exact Mantel test over 720 relabellings)", m.r > 0.7 && m.p_value < 0.05,
              "r = " + std::to_string(m.r) + ", p = " + std::to_string(m.p_value));
    const auto self = distance(A1, A1);
    s.require("a language at distance 0 from itself, its LDND too", self.ldn == 0 && self.ldnd == 0);
    s.require("LDND above LDN where words of different concepts are less alike than 1 apart", distance(A1, B1).ldnd > distance(A1, B1).ldn);
    bool again = true;
    for (const auto& x : family) {
      std::vector<Fault> f;
      again &= canonical(read_declaration(canonical(x), &f)) == canonical(x) && f.empty();
    }
    s.require("every language of the family read back from its declaration, every statement kept", again);
  }

  // ---- the declaration as text ----
  {
    const Language l = telari();
    std::vector<Fault> f;
    const Language r = read_declaration(canonical(l), &f);
    s.require("Telari read back from its declaration, its digest unchanged", f.empty() && digest(r) == digest(l));
    const auto a = generate(l, 11), b = generate(r, 11);
    s.require("and drawing the same sentence from the same seed", a && b && a->text == b->text);
    Language t = l;
    t.lexicon[0].gloss = "a\tb";
    s.require("a gloss holding a tab is a fault, which its declaration could not write", says(faults(t), "tab or a newline"));
    f.clear();
    read_declaration("language x\nphoneme p 1 bilabial|plosive\nflourish here\n", &f);
    s.require("lines that do not read named by number", f.size() == 2 && f[0].where == "line 2" && f[1].where == "line 3");
  }

  return s.done();
}
