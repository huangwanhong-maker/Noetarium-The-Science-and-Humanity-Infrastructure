// Forms: kinds of group as data, each with a template charter, and the grammar of formation read from charters.
//
// A group has a kind, a label from an open vocabulary (the design record of 2026-12-02, *Groups At Every Scale*, Definition G3): a
// society, a community, a commons, a guild, a cooperative, a polity, a foundation, a league, a working group, a committee, and the
// host, the root group of a node. A *form* gives a kind a template: a whole charter that is admitted and viable, the position its
// template gives the petitioner and the position it gives the other founders, and a note for persons. The catalogue
// (forms/data/catalogue.json, noetarium.forms/1) lists the forms this domain keeps; a group adds a kind of its own by amending its
// formation rules and writing a charter, and no code changes.
//
// Five templates are written here for the revision: the host (its registrar a person, every kind formed at a node decided by that
// office), the society (groups formed within it by its secretary, its council or as of right), the community (a steward who holds over,
// a deputy who acts while the office is vacant, a residual decision, working groups as of right and committees by the assembly), the
// working group (a convener, a workbook whose entries another member reviews) and the committee (nine seats at most, a quorum). They use
// what thesmos's decisions 0016 to 0019 give: the levels of the parts declared, continuity, formation, quorum. The older presets
// (commons, guild, cooperative, polity, foundation, league) serve as forms as they stand.
//
// Read as productions, the formation rules in force in a charter are a grammar (Definition G6): `productions` lists them.

#pragma once

#include <symploke/jsonld/json.hpp>
#include <thesmos/constitutions/constitutions.hpp>

#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace communities::forms {

using Json = symploke::jsonld::Json;
using thesmos::constitutions::Constitution;

struct Form {
  std::string kind, title, note;
  std::string charter;          // the file of its template, relative to the domain's directory
  std::string founder, others;  // the positions its template gives the petitioner and the other founders
  bool root = false;            // a form for a group formed within none
};

struct Catalogue {
  std::vector<Form> forms;
  std::vector<std::string> unread;
  const Form* find(const std::string& kind) const {
    for (const auto& f : forms)
      if (f.kind == kind) return &f;
    return nullptr;
  }
};

// Reads the catalogue from its written form.
inline Catalogue read(std::string_view text) {
  Catalogue out;
  auto str = [](const Json* j) { return j && j->is_string() ? j->text : std::string(); };
  Json doc;
  try {
    doc = symploke::jsonld::parse(text);
  } catch (const std::exception& e) {
    out.unread.push_back(std::string("the catalogue is not JSON: ") + e.what());
    return out;
  }
  if (!doc.is_object() || str(doc.get("format")) != "noetarium.forms/1") out.unread.push_back("the catalogue's format is not noetarium.forms/1");
  const Json* forms = doc.is_object() ? doc.get("forms") : nullptr;
  if (!forms || !forms->is_array()) {
    out.unread.push_back("the catalogue lists its forms");
    return out;
  }
  for (const Json& x : forms->items) {
    Form f;
    f.kind = str(x.get("kind")), f.title = str(x.get("title")), f.note = str(x.get("note")), f.charter = str(x.get("charter"));
    f.founder = str(x.get("founder")), f.others = str(x.get("others"));
    if (const Json* r = x.get("root"); r && r->is_bool()) f.root = r->truth;
    if (f.kind.empty() || f.charter.empty() || f.founder.empty()) out.unread.push_back("a form names its kind, its charter and its founder's position");
    else if (out.find(f.kind)) out.unread.push_back("the kind " + f.kind + " has two forms");
    else out.forms.push_back(std::move(f));
  }
  return out;
}

// The charter of a new group from a form's template: under its own name and, where one is given, with its own purpose; everything else
// as the template has it. The kind stays the template's, as its order.
inline std::string instantiate(std::string_view template_text, const std::string& name, const std::string& purpose = {}) {
  Json doc = symploke::jsonld::parse(template_text);
  if (!doc.is_object()) throw std::invalid_argument("communities::forms: a template is a charter, a JSON object");
  doc.set("name", Json::string(name));
  if (!purpose.empty()) doc.set("purpose", Json::string(purpose));
  return symploke::jsonld::dump(doc);
}

// The first holders a form gives: the petitioner in the founder's position, every other founder in the others'.
inline std::vector<std::pair<std::string, std::string>> first_holders(const Form& f, const std::string& petitioner, const std::vector<std::string>& others = {}) {
  std::vector<std::pair<std::string, std::string>> out = {{petitioner, f.founder}};
  for (const auto& p : others)
    if (p != petitioner) out.push_back({p, f.others.empty() ? f.founder : f.others});
  return out;
}

// The productions of the grammar of formation in force in a charter: one for each kind of group it forms within.
inline std::vector<std::string> productions(const Constitution& c) {
  std::vector<std::string> out;
  for (const auto& [kind, rule] : c.formation.kinds) out.push_back(thesmos::formation::production(rule));
  return out;
}

}  // namespace communities::forms
