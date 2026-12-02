// Checks of the forms: the catalogue read, each form's template a charter of its kind that is admitted and viable with a person as its
// founder; the host's formation rules reading, one for each kind the catalogue offers below the root, each decided by its registrar;
// a template instantiated under a name and a purpose; the first holders a form gives; and the productions of the grammar of formation
// read from the host's, the society's and the community's charters.

#include <communities/forms/forms.hpp>

#include <calx/verification/check.hpp>

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace communities;
namespace cn = thesmos::constitutions;

namespace {
std::string slurp(const std::string& path) {
  std::ifstream in(path);
  std::stringstream s;
  s << in.rdbuf();
  return s.str();
}
bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }
}  // namespace

int main() {
  calx::verification::Suite s;
  const std::string root = COMMUNITIES_DATA;
  const forms::Catalogue catalogue = forms::read(slurp(root + "/forms/data/catalogue.json"));

  {
    std::size_t sound = 0;
    std::string first;
    for (const auto& f : catalogue.forms) {
      const std::string text = slurp(root + "/" + f.charter);
      std::string why;
      try {
        const cn::Constitution c = cn::read(text);
        const auto faults = cn::admission(c);
        const auto viable = cn::viability(c, {{"a founder", f.founder}});
        if (c.order != f.kind) why = "its order is " + c.order;
        else if (!faults.empty()) why = "condition " + std::to_string(faults.front().condition) + ": " + faults.front().reason;
        else if (!viable.viable()) why = viable.findings.front();
        else if (!c.positions.count(f.founder) || (!f.others.empty() && !c.positions.count(f.others))) why = "it lacks the positions the form gives its founders";
        else if (!cn::may_hold(c, f.founder, thesmos::kernel::Kind::person)) why = "a person may not hold its founder's position";
      } catch (const std::exception& e) {
        why = e.what();
      }
      sound += why.empty();
      if (!why.empty() && first.empty()) first = f.kind + ": " + why;
    }
    s.require("the catalogue lists twelve forms, the host the one root; each form's template reads as a charter of its kind, is admitted by the nine conditions, is viable with "
              "its founder as first holder, and gives its founder a position a person may hold",
              catalogue.unread.empty() && catalogue.forms.size() == 12 && catalogue.find("host") && catalogue.find("host")->root && sound == catalogue.forms.size(),
              std::to_string(sound) + " of " + std::to_string(catalogue.forms.size()) + (first.empty() ? "" : "; first: " + first) +
                  (catalogue.unread.empty() ? "" : "; " + catalogue.unread.front()));
  }
  {
    const cn::Constitution host = cn::read(slurp(root + "/forms/data/host.json"));
    std::size_t ruled = 0, by_office = 0;
    for (const auto& f : catalogue.forms) {
      if (f.root) continue;
      const auto r = host.formation.kinds.find(f.kind);
      ruled += r != host.formation.kinds.end();
      by_office += r != host.formation.kinds.end() && r->second.by == "office";
    }
    s.require("the host forms every kind the catalogue offers below the root, each petition decided by its registrar, an office a person holds; its rules read, and its "
              "register has its keeper",
              host.formation.unread.empty() && ruled == catalogue.forms.size() - 1 && by_office == ruled && host.formation.registrar == "registrar" &&
                  host.positions.at("registrar") == std::vector<std::string>{"person"},
              std::to_string(ruled) + " ruled, " + std::to_string(by_office) + " by office");
  }
  {
    const forms::Form& f = *catalogue.find("community");
    const std::string charter = forms::instantiate(slurp(root + "/" + f.charter), "readers circle", "To read one book a month and say what it changed.");
    const cn::Constitution c = cn::read(charter);
    const auto holders = forms::first_holders(f, "ana", {"ben", "ana", "cy"});
    bool refused = false;
    try {
      forms::instantiate("[1]", "x");
    } catch (const std::exception&) {
      refused = true;
    }
    s.require("a template becomes the charter of a new group under its own name and purpose, its kind kept; the form gives the petitioner the founder's position and every other "
              "founder the others'",
              c.name == "readers circle" && has(c.purpose, "one book a month") && c.order == "community" && cn::admission(c).empty() &&
                  holders == std::vector<std::pair<std::string, std::string>>{{"ana", "steward"}, {"ben", "member"}, {"cy", "member"}} && refused);
  }
  {
    const auto of_society = forms::productions(cn::read(slurp(root + "/forms/data/society.json")));
    const auto of_community = forms::productions(cn::read(slurp(root + "/forms/data/community.json")));
    const auto of_group = forms::productions(cn::read(slurp(root + "/forms/data/working-group.json")));
    bool league = false;
    for (const auto& p : of_society) league = league || p == "league -> group{2,*}";
    s.require("read as productions, a society's formation rules form communities, leagues of two groups at least, working groups and committees; a community's form working "
              "groups and committees; a working group forms nothing, which ends the recursion on that branch",
              of_society.size() == 4 && league && of_community.size() == 2 && of_group.empty(), std::to_string(of_society.size()) + " and " + std::to_string(of_community.size()));
  }
  return s.done();
}
