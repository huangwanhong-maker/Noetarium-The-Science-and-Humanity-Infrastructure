// An invented example: a relief on tips with a cliff, two open terms and enforcement that can be swamped (ADR 0211).
//
// THE ACT IS INVENTED. It is stylised after public debate about exempting tips from income tax, and it is no jurisdiction's statute:
// its terms, rules, kinds, numbers and arguments are declared here to show what scrutiny does, and nothing in it describes any real law
// or its effects.
//
// The Gratuities Relief Act (invented). §1 relieves a worker's "qualified tips" received in "an occupation that customarily received
// tips"; the relief ends entirely above an earnings threshold (a cliff). Two open terms:
//
//   tip          "qualified tip": voluntary only (amounts a customer chooses to give) | service charges too (mandatory charges labelled
//                as gratuities)
//   occupation   "an occupation that customarily received tips": listed (a list the agency publishes) | any tipped (any occupation in
//                which tips are received)
//
// Three kinds: tipped staff near the threshold (work longer, or hold their earnings below it), restaurants (leave tips voluntary, or
// turn part of wages into a service charge, cheaper the more restaurants do it as customers grow used to it) and employers in other
// sectors (pay wages, or pay part as "tips"). Where a reading makes relabelled pay a qualified tip it is lawful and relieved; where it
// does not, claiming relief on it is unlawful, detected by an authority whose capacity is spread over all unlawful claims.
//
// Criteria, each declared by someone for a purpose: the relief's cost (the treasury), relief reaching kinds not intended and failing
// to reach the kind intended (the act's sponsors: the law's purpose), like earners treated alike (an equity analyst), the level of
// breach (the agency), staff who work longer (a labour economist), and each kind's welfare by Pareto's order (reported, not ranked).
//
// Variants: as enacted; service charges excluded; occupations listed; a taper for the cliff; all three; all three with heavier
// penalties; and a general earnings credit in place of the relief on tips.

#pragma once

#include <legislation/scrutiny/scrutiny.hpp>

namespace legislation::scrutiny::examples {

inline World tip_relief_world() {
  World w;
  w.id = "an invented economy of tips";
  w.kinds = {
      Kind{"tipped", "tipped staff near the threshold", 1.0, {"work longer", "hold below"}, {1.0, 0.0}, 0.0, Protocol::logit, 1.0},
      Kind{"restaurants", "restaurants", 0.5, {"voluntary tips", "service charge"}, {0.0, -0.3}, 0.1, Protocol::logit, 1.0},
      Kind{"others", "employers in other sectors", 2.0, {"wages", "pay as tips"}, {0.0, -0.2}, 0.1, Protocol::logit, 1.0},
  };
  w.interactions = {{"restaurants", "service charge", "restaurants", "service charge", 0.5, "customers grow used to service charges"}};
  w.enforcement = {0.4, 0.05};
  w.eta = 0.05;
  return w;
}

inline Law tip_relief_act() {
  Law L;
  L.id = "gratuities-relief-act";
  L.title = "The Gratuities Relief Act (invented)";
  L.terms = {
      Term{"tip", "qualified tip", {"voluntary only", "service charges too"}, {"the agency's guidance", "restaurant associations"}},
      Term{"occupation", "an occupation that customarily received tips", {"listed", "any tipped"}, {"the agency's list", "employers' advisers"}},
  };
  auto rule = [](std::string id, std::string prov, std::string kind, std::string action, std::vector<std::pair<std::string, std::string>> when,
                 bool prohibits, double transfer, double sanction, double relief, std::string text) {
    Rule r;
    r.id = std::move(id), r.provision = std::move(prov), r.kind = std::move(kind), r.action = std::move(action), r.when = std::move(when);
    r.prohibits = prohibits, r.transfer = transfer, r.sanction = sanction, r.text = std::move(text);
    if (relief != 0) r.quantities["relief"] = relief;
    return r;
  };
  L.rules = {
      rule("R1", "§1(1)", "tipped", "hold below", {}, false, 1.2, 0, 1.2, "qualified tips relieved below the threshold"),
      rule("R2a", "§1(2)", "restaurants", "service charge", {{"tip", "service charges too"}}, false, 0.6, 0, 1.2,
           "a service charge is a qualified tip: relieved, and part of the relief taken back in wages"),
      rule("R2b", "§1(2), §4", "restaurants", "service charge", {{"tip", "voluntary only"}}, true, 0.6, 2.0, 1.2,
           "relief claimed on a service charge is not due: a penalty where detected"),
      rule("R3a", "§1(3)", "others", "pay as tips", {{"occupation", "any tipped"}}, false, 0.9, 0, 1.0,
           "pay received as tips in any occupation is relieved"),
      rule("R3b", "§1(3), §4", "others", "pay as tips", {{"occupation", "listed"}}, true, 0.9, 2.0, 1.0,
           "relief claimed outside the listed occupations is not due: a penalty where detected"),
  };
  L.arguments = {
      Argument{"text-sc", "tip", "service charges too", "text", "the act defines a tip as an amount paid to the worker by reason of the service, and says nothing of how it is set"},
      Argument{"purpose-vol", "tip", "voluntary only", "purpose", "the act's purpose is relief for what customers choose to give"},
      Argument{"text-any", "occupation", "any tipped", "text", "\"customarily received tips\" describes the occupation, not a list"},
      Argument{"system-listed", "occupation", "listed", "system", "the act directs the agency to publish the occupations, which presupposes a list"},
  };
  return L;
}

inline std::vector<History> tip_relief_histories() {
  return {
      History{"in place", "the conduct in place before the act", {{0.9, 0.1}, {0.95, 0.05}, {0.98, 0.02}}},
      History{"relabelled", "the conduct a lax first year left: most restaurants and employers already relabelling", {{0.9, 0.1}, {0.2, 0.8}, {0.2, 0.8}}},
  };
}

inline std::vector<Variant> tip_relief_variants() {
  Amendment fix_tip{Amendment::Op::fix, "tip", "voluntary only", 0, {}, "a qualified tip is voluntary only: service charges are excluded"};
  Amendment fix_occ{Amendment::Op::fix, "occupation", "listed", 0, {}, "occupations are those the agency lists"};
  Rule taper;
  taper.id = "R1t", taper.provision = "§1(1A)", taper.kind = "tipped", taper.action = "work longer", taper.transfer = 0.8, taper.quantities["relief"] = 0.8;
  taper.text = "above the threshold the relief tapers instead of ending";
  Amendment add_taper{Amendment::Op::add, "", "", 0, taper, "the cliff becomes a taper"};
  Amendment heavier2{Amendment::Op::set, "R2b", "sanction", 4.0, {}, "the penalty for relief not due is doubled"};
  Amendment heavier3{Amendment::Op::set, "R3b", "sanction", 4.0, {}, "the penalty for relief not due is doubled"};
  std::vector<Amendment> credit;
  for (const char* r : {"R2a", "R2b", "R3a", "R3b"}) credit.push_back(Amendment{Amendment::Op::drop, r, "", 0, {}, std::string("rule ") + r + " repealed"});
  credit.push_back(Amendment{Amendment::Op::set, "R1", "transfer", 1.0, {}, "the relief becomes an earnings credit of 1.0"});
  credit.push_back(Amendment{Amendment::Op::set, "R1", "quantity:relief", 1.0, {}, ""});
  auto creditrule = [](std::string id, std::string kind, std::string action, double transfer) {
    Rule r;
    r.id = std::move(id), r.provision = "§1 (credit)", r.kind = std::move(kind), r.action = std::move(action), r.transfer = transfer, r.quantities["relief"] = 1.0;
    r.text = "every low earner's credit, whatever the pay is called";
    return r;
  };
  for (auto r : {creditrule("C1", "tipped", "work longer", 1.0), creditrule("C2", "restaurants", "voluntary tips", 0.5), creditrule("C3", "restaurants", "service charge", 0.5),
                 creditrule("C4", "others", "wages", 0.45), creditrule("C5", "others", "pay as tips", 0.45)})
    credit.push_back(Amendment{Amendment::Op::add, "", "", 0, r, "the credit for " + r.kind + " doing " + r.action});
  return {
      Variant{"enacted", "as enacted", {}},
      Variant{"no service charges", "service charges excluded", {fix_tip}},
      Variant{"listed", "occupations listed", {fix_occ}},
      Variant{"taper", "a taper for the cliff", {add_taper}},
      Variant{"closed", "both terms fixed, and a taper", {fix_tip, fix_occ, add_taper}},
      Variant{"closed, heavier", "both terms fixed, a taper, and doubled penalties", {fix_tip, fix_occ, add_taper, heavier2, heavier3}},
      Variant{"credit", "a general earnings credit instead", credit},
  };
}

inline std::vector<Criterion> tip_relief_criteria(const World& w) {
  auto decl = [](std::string kind) {
    MeasureDecl d;
    d.kind = std::move(kind);
    return d;
  };
  using he::Better;
  using he::SetOrder;
  std::vector<Criterion> c;
  auto cost = decl("amount");
  cost.quantity = "relief", cost.unit = "relief";
  c.push_back(criterion(w, "cost", "what the relief costs", "the treasury", cost, Better::lesser));
  auto unintended = decl("reached");
  unintended.quantity = "relief", unintended.threshold = 0.05, unintended.outside = {"tipped"};
  c.push_back(criterion(w, "unintended", "relief reaching kinds the act does not intend", "the act's sponsors", unintended, Better::lesser, SetOrder::both, "{}", 0, true, true));
  auto intended = decl("reached");
  intended.quantity = "relief", intended.threshold = 0.05, intended.outside = {"restaurants", "others"};
  c.push_back(criterion(w, "intended", "relief reaching the kind the act intends", "the act's sponsors", intended, Better::greater, SetOrder::both, "{tipped}", 0, true, true));
  auto alike = decl("alike");
  alike.quantity = "relief", alike.tol = 0.05, alike.likeness = {{"tipped", "restaurants", "others"}};
  c.push_back(criterion(w, "alike", "like earners treated alike", "an equity analyst", alike, Better::greater, SetOrder::both, "{tipped restaurants others}"));
  auto breach = decl("breach");
  breach.cuts = {0.05, 0.3}, breach.levels = {"widespread", "some", "none"};
  c.push_back(criterion(w, "breach", "how much conduct breaks the act", "the agency", breach, Better::greater, SetOrder::both, "some"));
  auto work = decl("share");
  work.conduct = {{"tipped", "work longer"}};
  c.push_back(criterion(w, "work", "staff near the threshold who work longer", "a labour economist", work, Better::greater));
  c.push_back(criterion(w, "welfare", "each kind's welfare, by Pareto's order", "reported for deliberation", decl("payoffs"), Better::greater, SetOrder::both, std::nullopt, 0, false));
  return c;
}

inline Scrutiny tip_relief() {
  Scrutiny S;
  S.world = tip_relief_world();
  S.law = tip_relief_act();
  S.variants = tip_relief_variants();
  S.histories = tip_relief_histories();
  S.criteria = tip_relief_criteria(S.world);
  return S;
}

}  // namespace legislation::scrutiny::examples
