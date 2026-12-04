// Checks of linguistics/vitality: every level of EGIDS reached by its path through Lewis and Simons's five questions, and each
// unanswered or misanswered question named; a UNESCO profile read factor by factor without a sum, its weakest factors and those
// not assessed said, its grades held to their ranges.

#include <linguistics/vitality/vitality.hpp>

#include <calx/verification/check.hpp>

#include <string>

using namespace linguistics;
using namespace linguistics::vitality;

int main() {
  calx::verification::Suite s;
  const auto level = [](std::string identity, std::string official = "", int transmit = -1, std::string literacy = "", std::string youngest = "") {
    Answers a;
    a.identity = identity; a.official = official; a.all_parents_transmit = transmit; a.literacy = literacy; a.youngest = youngest;
    return egids(a);
  };
  s.require("historical identity: 10 Extinct", level("historical").level == "10" && level("historical").label == std::string("Extinct"));
  s.require("heritage identity: 9 Dormant", level("heritage").level == "9" && level("heritage").label == std::string("Dormant"));
  s.require("vehicular, international: 0 International", level("vehicular", "international").level == "0");
  s.require("vehicular, national: 1 National", level("vehicular", "national").level == "1");
  s.require("vehicular, regional: 2 Provincial", level("vehicular", "regional").level == "2" && level("vehicular", "regional").label == std::string("Provincial"));
  s.require("vehicular, not official: 3 Wider Communication", level("vehicular", "none").level == "3");
  s.require("home, all parents transmit, institutional literacy: 4 Educational", level("home", "", 1, "institutional").level == "4");
  s.require("home, all transmit, incipient literacy: 5 Developing", level("home", "", 1, "incipient").level == "5");
  s.require("home, all transmit, no literacy: 6a Vigorous", level("home", "", 1, "none").level == "6a");
  s.require("home, not all transmit, children speak it: 6b Threatened", level("home", "", 0, "", "children").level == "6b");
  s.require("parents the youngest proficient: 7 Shifting", level("home", "", 0, "", "parents").level == "7" && level("home", "", 0, "", "parents").label == std::string("Shifting"));
  s.require("grandparents: 8a Moribund", level("home", "", 0, "", "grandparents").level == "8a");
  s.require("great-grandparents: 8b Nearly Extinct", level("home", "", 0, "", "great-grandparents").level == "8b");
  const auto p = level("home", "", 0, "", "grandparents");
  s.require("the path says why: three questions and their answers",
            p.path == std::vector<std::string>{"identity function: home", "all parents transmitting: no", "youngest proficient generation: grandparents"});
  s.require("a home language whose transmission is not answered is not placed", !level("home").fault.empty() && level("home").level.empty());
  s.require("an identity outside the four named", !level("ceremonial").fault.empty());
  s.require("a vehicular language without its official use", !level("vehicular").fault.empty());

  Profile pr;
  pr.language = "an invented language";
  pr.grades = {2, -1, 1, 2, 0, 3, 4, 4, 1};
  pr.speakers = 320;
  s.require("a profile in range has no faults", faults(pr).empty());
  const auto r = read(pr);
  s.require("its weakest factor: 5, response to new domains and media, at 0", r.lowest == 0 && r.weakest == std::vector<int>{5});
  s.require("transmission named by its grade", r.transmission == "severely endangered");
  pr.grades[4] = -1;
  const auto r2 = read(pr);
  s.require("with Factor 5 not assessed: the weakest are 3 and 9 at 1, and 5 is missing", r2.lowest == 1 && r2.weakest == std::vector<int>{3, 9} && r2.missing == std::vector<int>{5});
  pr.grades[2] = 7;
  s.require("a grade of 7 refused", !faults(pr).empty());
  s.require("nine factors, the second a number", factors().size() == 9 && !factors()[1].graded && factors()[0].graded);
  return s.done();
}
