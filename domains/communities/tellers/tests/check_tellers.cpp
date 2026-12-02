// Checks of the tellers: ballots kept as written counted by each named method, on worked examples whose answers are known by hand: a
// plurality; an approval count; Borda's count; an instant runoff in which the leader on first preferences loses; a Condorcet winner, and
// a cycle that has none; ties reported as several winners; spoiled ballots set aside; a method no teller counts refused.

#include <communities/tellers/tellers.hpp>

#include <calx/verification/check.hpp>

#include <map>
#include <string>

using namespace communities;
using Ballots = std::map<std::string, std::string>;

int main() {
  calx::verification::Suite s;
  {
    const Ballots b = {{"v1", "a"}, {"v2", " b "}, {"v3", "a"}, {"v4", "c"}, {"v5", ""}};
    const auto t = tellers::tell("plurality", b);
    s.require("a plurality counts the option each ballot names, spaces trimmed, an empty ballot spoiled: a has 2 of 4 and wins",
              t.ok && t.options == std::vector<std::string>{"a", "b", "c"} && t.scores == std::vector<double>{2, 1, 1} && t.winners == std::vector<std::string>{"a"} &&
                  t.spoiled == std::vector<std::string>{"v5"} && t.counted == 4 && t.text.find("a wins") != std::string::npos,
              t.text);
    const auto tie = tellers::tell("plurality", {{"v1", "a"}, {"v2", "b"}});
    s.require("a tie is reported as several winners and never broken", tie.winners == std::vector<std::string>{"a", "b"} && tie.text.find("a tie among a, b") != std::string::npos, tie.text);
  }
  {
    const auto t = tellers::tell("approval", {{"v1", "a, b"}, {"v2", "b"}, {"v3", "b, c"}, {"v4", "a"}, {"v5", "a, a"}});
    s.require("an approval count gives each option the ballots that list it; a ballot that lists an option twice is spoiled: b has 3, a 2, c 1",
              t.ok && t.scores == std::vector<double>{2, 3, 1} && t.winners == std::vector<std::string>{"b"} && t.spoiled == std::vector<std::string>{"v5"}, t.text);
  }
  {
    // Three options, five ballots: a > b > c (2), b > c > a (2), c > b > a (1). Borda: a 4, b 7, c 4.
    const Ballots b = {{"v1", "a > b > c"}, {"v2", "a > b > c"}, {"v3", "b > c > a"}, {"v4", "b > c > a"}, {"v5", "c > b > a"}};
    const auto borda = tellers::tell("borda", b);
    s.require("Borda's count scores each option by the options ranked below it: a 4, b 7, c 4, and b wins",
              borda.ok && borda.scores == std::vector<double>{4, 7, 4} && borda.winners == std::vector<std::string>{"b"}, borda.text);
    const auto condorcet = tellers::tell("condorcet", b);
    s.require("b beats a by 3 to 2 and c by 4 to 1, and is the Condorcet winner", condorcet.ok && condorcet.winners == std::vector<std::string>{"b"}, condorcet.text);
  }
  {
    // a leads on first preferences (4 of 9) and loses the runoff: c (2) is eliminated first, its ballots go to b, and b has 5.
    const Ballots b = {{"v1", "a > b > c"}, {"v2", "a > b > c"}, {"v3", "a > c > b"}, {"v4", "a > b > c"}, {"v5", "b > c > a"}, {"v6", "b > c > a"},
                       {"v7", "b > a > c"}, {"v8", "c > b > a"}, {"v9", "c > b > a"}};
    const auto runoff = tellers::tell("instant runoff", b);
    const auto plurality = tellers::tell("plurality", {{"v1", "a"}, {"v2", "a"}, {"v3", "a"}, {"v4", "a"}, {"v5", "b"}, {"v6", "b"}, {"v7", "b"}, {"v8", "c"}, {"v9", "c"}});
    s.require("in an instant runoff the option with fewest first preferences is eliminated and its ballots pass on: the leader on first preferences, a with 4 of 9, loses to b "
              "with 5",
              runoff.ok && runoff.winners == std::vector<std::string>{"b"} && runoff.scores == std::vector<double>{4, 5, 0} && plurality.winners == std::vector<std::string>{"a"},
              runoff.text);
  }
  {
    const auto cycle = tellers::tell("condorcet", {{"v1", "a > b > c"}, {"v2", "b > c > a"}, {"v3", "c > a > b"}});
    const auto unknown = tellers::tell("acclamation", {{"v1", "a"}});
    const auto none = tellers::tell("borda", {});
    s.require("a cycle of three has no Condorcet winner, and the teller says so; a method no teller counts is refused; no ballots give no tally",
              cycle.ok && cycle.winners.empty() && cycle.reason == "no option beats every other" && !unknown.ok && unknown.reason.find("acclamation") != std::string::npos && none.ok &&
                  none.counted == 0 && tellers::methods().size() == 5,
              cycle.text + " | " + unknown.reason);
  }
  return s.done();
}
