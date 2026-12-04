// Checks of linguistics/glossing: the Leipzig Glossing Rules' own examples read as well formed (Rule 2's Lezgian "Gila abur-u-n
// ferma hamišaluǧ güǧüna amuq'-da-č", Rule 4's Turkish "çık-mak", Rule 5's person and number, Rule 9's Tagalog infix); and every
// fault the checkable rules name, each found on a gloss made to break it.

#include <linguistics/glossing/glossing.hpp>

#include <calx/verification/check.hpp>

#include <string>
#include <vector>

using namespace linguistics;
using namespace linguistics::glossing;

namespace {
bool says(const std::vector<Fault>& f, const std::string& part) {
  for (const auto& x : f)
    if (x.what.find(part) != std::string::npos) return true;
  return false;
}
}  // namespace

int main() {
  calx::verification::Suite s;

  // The Rules' example (2), Lezgian (Haspelmath 1993): "Now their farm will not stay behind forever."
  Interlinear lez;
  lez.language = "lez";
  lez.words = {"Gila", "aburun", "ferma", "hamišaluǧ", "güǧüna", "amuq'dač"};
  lez.segmented = {"Gila", "abur-u-n", "ferma", "hamišaluǧ", "güǧüna", "amuq'-da-č"};
  lez.glosses = {"now", "they-OBL-GEN", "farm", "forever", "behind", "stay-FUT-NEG"};
  lez.translation = "Now their farm will not stay behind forever.";
  s.require("Leipzig's Lezgian example (2) is well formed", check(lez).empty(), check(lez).empty() ? "" : check(lez)[0].what);
  s.require("its labels in order of first use", labels("they-OBL-GEN") == std::vector<std::string>{"OBL", "GEN"});

  // Rule 4: Turkish çık-mak 'come.out-INF'; Rule 5: Italian and person-number.
  Interlinear tur;
  tur.words = {"çıkmak"};
  tur.segmented = {"çık-mak"};
  tur.glosses = {"come.out-INF"};
  s.require("Rule 4: one element glossed by several joined by periods", check(tur).empty());
  s.require("Rule 5: 3SG, 1PL and NPST are labels", known_label("3SG") && known_label("1PL") && known_label("NPST") && known_label("2"));
  s.require("a label of one's own is refused until declared", !known_label("HAB") && known_label("HAB", {"HAB"}));

  // Rule 9: Tagalog b<um>ili 'buy<ACTFOC>' (the Rules' example (21)).
  Interlinear tgl;
  tgl.words = {"bumili"};
  tgl.segmented = {"b<um>ili"};
  tgl.glosses = {"buy<AT>"};
  s.require("Rule 9: an infix in angle brackets, its label declared", check(tgl, {"AT"}).empty());
  s.require("and its label refused when not declared", says(check(tgl), "the label AT is not a standard abbreviation"));

  // Faults.
  Interlinear bad = lez;
  bad.glosses.pop_back();
  s.require("Rule 1: words and glosses that do not align", says(check(bad), "Rule 1: 6 words and 5 glosses"));
  bad = lez;
  bad.glosses[1] = "they-GEN";
  s.require("Rule 2: two affix boundaries in the word, one in its gloss", says(check(bad), "Rule 2: 2 affix boundaries in \"abur-u-n\" and 1"));
  bad = lez;
  bad.segmented[1] = "abur-u=n";
  bad.words[1] = "aburun";
  s.require("Rule 2: a clitic boundary in the word and none in the gloss", says(check(bad), "clitic boundaries"));
  bad = lez;
  bad.glosses[0] = "right now";
  s.require("Rule 4: a space in a gloss", says(check(bad), "holds a space"));
  bad = lez;
  bad.segmented[2] = "fer-ma";
  bad.glosses[2] = "farm-PLURAL";
  s.require("a label that is no standard abbreviation", says(check(bad), "the label PLURAL"));
  bad = lez;
  bad.segmented[1] = "abur-u-m";
  s.require("a segmentation that does not spell its word", says(check(bad), "does not spell the word"));
  bad = tgl;
  bad.glosses[0] = "buy-AT";
  s.require("Rule 9: an infix glossed as a suffix", says(check(bad, {"AT"}), "Rule 9") && says(check(bad, {"AT"}), "Rule 2"));

  // Printing aligns the glosses beneath their words, counted in characters.
  const std::string p = print(tur);
  s.require("printed in two aligned lines", p == "çık-mak\ncome.out-INF", p);
  s.require("the appendix's abbreviations, N- (non-) read as a prefix", leipzig().size() == 83, std::to_string(leipzig().size()));
  bad = tur;
  bad.glosses[0] = "come.out--INF";
  s.require("Rule 4: an empty part between two boundaries", says(check(bad), "an empty part"));

  return s.done();
}
