// Admission: an evaluation space enters hermeneia's semantic spaces (spaces/space.hpp) as the thin category of its order.
//
// hermeneia operates on no space that kategoria has not certified (its CLAUDE.md, invariant 5). A space of evaluation is certified
// through the category its established order makes, one arrow x → y exactly when x le y (kategoria::finite::preorder), or, when it
// establishes no preorder, the discrete category of its values; the category is then admitted by spaces::admit_space, which asks
// kategoria to verify it. A space too large to list is admitted on a sample of its values, and the verdict says so: the admission
// is then evidence about the sample, its order's laws being what theories.hpp established for the whole space.

#pragma once

#include <hermeneia/evaluation/theories.hpp>
#include <hermeneia/spaces/space.hpp>

#include <kategoria/finite/category.hpp>

#include <cstddef>
#include <string>
#include <vector>

namespace hermeneia::evaluation {

inline spaces::AdmittedSpace admit(const Space& s, const Profile& p, std::size_t at_most = 32, std::uint64_t seed = 20261204) {
  auto listed = s.elements(at_most);
  std::vector<Value> vs = distinct(listed ? *listed : s.sample(at_most, seed));
  if (vs.size() > at_most) vs.resize(at_most);
  std::vector<std::string> names;
  for (std::size_t i = 0; i < vs.size(); i++) {
    std::string n = s.print(vs[i]);
    for (const auto& m : names)
      if (m == n) n += "#" + std::to_string(i);
    names.push_back(n);
  }
  kategoria::spaces::SpaceCategory sc;
  sc.name = s.id();
  spaces::CarrierFamily family = spaces::CarrierFamily::discrete_set;
  if (p.has("preorder")) {
    std::vector<std::vector<char>> leq(vs.size(), std::vector<char>(vs.size(), 0));
    for (std::size_t a = 0; a < vs.size(); a++)
      for (std::size_t b = 0; b < vs.size(); b++) leq[a][b] = s.holds("le", {vs[a], vs[b]}).value_or(false) ? 1 : 0;
    sc.category = kategoria::finite::preorder(names, leq, s.id());
    family = spaces::CarrierFamily::order_lattice;
  } else {
    sc.category = kategoria::finite::discrete(names, s.id());
  }
  spaces::SemanticSpace spec;
  spec.id = s.id();
  spec.family = family;
  spec.category_spec = sc;
  auto adm = spaces::admit_space(spec);
  adm.admission_verdict.with("carrier", listed ? "every element" : "a sample of " + std::to_string(vs.size()) + " values");
  return adm;
}

}  // namespace hermeneia::evaluation
