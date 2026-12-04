// The vitality of a language (ADR 0215): UNESCO's nine factors as a profile, and the Expanded Graded Intergenerational
// Disruption Scale by its decision tree.
//
// UNESCO. The Ad Hoc Expert Group on Endangered Languages (2003, Language Vitality and Endangerment, UNESCO) gives nine factors:
// (1) intergenerational transmission, (2) the absolute number of speakers, (3) their proportion within the total population,
// (4) trends in existing language domains, (5) response to new domains and media, (6) materials for language education and
// literacy, (7) governmental and institutional language attitudes and policies, (8) community members' attitudes towards their
// own language, (9) the amount and quality of documentation. Every factor but the second is graded 0 to 5 (Factor 9 from 0, "undocumented", to
// 5, "superlative"); the second is a number. The document warns that the factors are not to be added up: "a language that ranks
// high according to one criterion might deserve immediate and urgent attention according to another". A profile is kept, and
// what it shows is said factor by factor; nothing here sums it.
//
// EGIDS. Lewis and Simons (2010, Assessing endangerment: expanding Fishman's GIDS, Revue roumaine de linguistique 55, 103–120)
// extend Fishman's scale (1991, Reversing Language Shift) to thirteen levels, 0 International to 10 Extinct, reached by five
// questions: the language's identity function (historical, heritage, home, vehicular); for a vehicular language its official use
// (international, national, regional, none); for a home language whether all parents transmit it; if they do, its literacy
// (institutional, incipient, none); if they do not, the youngest generation of proficient speakers (children, parents,
// grandparents, great-grandparents). Each answer is kept on the path, so that a level says why it is that level.

#pragma once

#include <linguistics/core/core.hpp>

#include <array>
#include <string>
#include <vector>

namespace linguistics::vitality {

struct Factor {
  int number = 0;
  const char* name = "";
  bool graded = true;  // false: a number (Factor 2)
};

inline const std::array<Factor, 9>& factors() {
  static const std::array<Factor, 9> f = {{
      {1, "intergenerational language transmission", true},
      {2, "absolute number of speakers", false},
      {3, "proportion of speakers within the total population", true},
      {4, "trends in existing language domains", true},
      {5, "response to new domains and media", true},
      {6, "materials for language education and literacy", true},
      {7, "governmental and institutional language attitudes and policies, including official status and use", true},
      {8, "community members' attitudes towards their own language", true},
      {9, "amount and quality of documentation", true},
  }};
  return f;
}

// The names UNESCO gives the grades of Factor 1, intergenerational transmission.
inline const char* transmission_grade(int g) {
  switch (g) {
    case 5: return "safe";
    case 4: return "unsafe";
    case 3: return "definitively endangered";  // so the 2003 document; the Atlas writes "definitely"
    case 2: return "severely endangered";
    case 1: return "critically endangered";
    case 0: return "extinct";
    default: return "not assessed";
  }
}

struct Profile {
  std::string language;
  std::array<int, 9> grades{-1, -1, -1, -1, -1, -1, -1, -1, -1};  // −1 not assessed; grades[1] unused (Factor 2 is a number)
  long long speakers = -1;                                         // Factor 2; −1 not known
  std::string source, date;                                        // who assessed it, and when
};

inline std::vector<Fault> faults(const Profile& p) {
  std::vector<Fault> out;
  for (std::size_t i = 0; i < 9; i++) {
    if (i == 1) continue;
    const int g = p.grades[i];
    if (g < -1 || g > 5) out.push_back({"factor " + std::to_string(i + 1), "a grade lies in 0–5, or −1 when not assessed"});
  }
  if (p.speakers < -1) out.push_back({"factor 2", "a number of speakers is not negative"});
  return out;
}

struct Reading {
  std::vector<int> weakest;   // the graded factors at the lowest grade assessed
  int lowest = -1;
  std::vector<int> missing;   // factors not assessed
  std::string transmission;   // Factor 1's name for its grade
};

// What a profile shows without adding it up: the factors at its lowest grade, those not assessed, transmission by its name.
inline Reading read(const Profile& p) {
  Reading r;
  for (std::size_t i = 0; i < 9; i++) {
    if (i == 1) { if (p.speakers < 0) r.missing.push_back(2); continue; }
    const int g = p.grades[i];
    if (g < 0) { r.missing.push_back(static_cast<int>(i + 1)); continue; }
    if (r.lowest < 0 || g < r.lowest) { r.lowest = g; r.weakest = {static_cast<int>(i + 1)}; }
    else if (g == r.lowest) r.weakest.push_back(static_cast<int>(i + 1));
  }
  r.transmission = transmission_grade(p.grades[0]);
  return r;
}

// ---- EGIDS --------------------------------------------------------------------------------------------------------------------

struct Answers {
  std::string identity;          // historical, heritage, home, vehicular
  std::string official;          // vehicular: international, national, regional, none
  int all_parents_transmit = -1; // home: 1 yes, 0 no, −1 not answered
  std::string literacy;          // institutional, incipient, none
  std::string youngest;          // children, parents, grandparents, great-grandparents
};

struct Level {
  std::string level;   // "0" … "10", with 6a, 6b, 8a, 8b
  std::string label;   // International … Extinct
  std::vector<std::string> path;  // each question with its answer
  std::string fault;   // a question not answered or answered outside its options
};

inline const char* egids_label(const std::string& level) {
  static const std::pair<const char*, const char*> t[] = {{"0", "International"}, {"1", "National"}, {"2", "Provincial"}, {"3", "Wider Communication"},
                                                         {"4", "Educational"}, {"5", "Developing"}, {"6a", "Vigorous"}, {"6b", "Threatened"},
                                                         {"7", "Shifting"}, {"8a", "Moribund"}, {"8b", "Nearly Extinct"}, {"9", "Dormant"}, {"10", "Extinct"}};
  for (const auto& [k, v] : t)
    if (level == k) return v;
  return "";
}

inline Level egids(const Answers& a) {
  Level out;
  const auto done = [&](const std::string& l) {
    out.level = l;
    out.label = egids_label(l);
    return out;
  };
  const auto fail = [&](const std::string& why) {
    out.fault = why;
    return out;
  };
  out.path.push_back("identity function: " + a.identity);
  if (a.identity == "historical") return done("10");
  if (a.identity == "heritage") return done("9");
  if (a.identity == "vehicular") {
    out.path.push_back("official use: " + a.official);
    if (a.official == "international") return done("0");
    if (a.official == "national") return done("1");
    if (a.official == "regional") return done("2");
    if (a.official == "none") return done("3");
    return fail("a vehicular language's official use is international, national, regional or none");
  }
  if (a.identity != "home") return fail("an identity function is historical, heritage, home or vehicular");
  if (a.all_parents_transmit < 0) return fail("whether all parents transmit the language is not answered");
  out.path.push_back(std::string("all parents transmitting: ") + (a.all_parents_transmit ? "yes" : "no"));
  if (a.all_parents_transmit) {
    out.path.push_back("literacy: " + a.literacy);
    if (a.literacy == "institutional") return done("4");
    if (a.literacy == "incipient") return done("5");
    if (a.literacy == "none") return done("6a");
    return fail("literacy is institutional, incipient or none");
  }
  out.path.push_back("youngest proficient generation: " + a.youngest);
  if (a.youngest == "children") return done("6b");
  if (a.youngest == "parents") return done("7");
  if (a.youngest == "grandparents") return done("8a");
  if (a.youngest == "great-grandparents") return done("8b");
  return fail("the youngest proficient generation is children, parents, grandparents or great-grandparents");
}

}  // namespace linguistics::vitality
