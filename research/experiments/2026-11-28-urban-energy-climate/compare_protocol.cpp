// Bind this experiment's JSON plan and eventual report to Peira's protocol comparison.
#include <peira/protocol/protocol.hpp>
#include <science/program.hpp>
#include <cmath>
#include <set>

using science::Json;
namespace protocol = peira::protocol;

template <class Document>
void read_design(Document& document, const Json& value) {
  document.population = value["population"].as_string();
  document.estimand = value["estimand"].as_string();
  document.analysis = value["analysis"].as_string();
  document.alpha = value["alpha"].as_number();
  const auto size = value["sample_size"].as_number();
  if (!(size > 0 && size <= 1000000 && std::floor(size) == size && document.alpha > 0 && document.alpha < 1))
    throw std::invalid_argument("invalid sample size or alpha");
  document.sample_size = static_cast<std::size_t>(size);
  document.multiplicity = value["multiplicity"].as_string();
  for (const auto& name : value["covariates"].as_array()) document.covariates.push_back(name.as_string());
  std::set<std::string> seen;
  auto read_outcomes = [&](const char* key, std::vector<protocol::Outcome>& out) {
    for (const auto& row : value[key].as_array()) {
      protocol::Outcome outcome{row["name"].as_string(),row["measure"].as_string(),row["time"].as_string()};
      if (outcome.name.empty() || outcome.measure.empty() || outcome.time.empty() || !seen.insert(outcome.name).second)
        throw std::invalid_argument("empty or repeated outcome");
      out.push_back(outcome);
    }
  };
  read_outcomes("primary", document.primary);
  read_outcomes("secondary", document.secondary);
}

int main(int argc, char** argv) {
  return science::program::run(argc, argv, [](const Json& request) {
    const auto& source = request["plan"];
    protocol::Plan plan;
    plan.id = source["id"].as_string();
    plan.registered = source["registered"].as_string();
    read_design(plan, source);
    if (plan.id.empty() || plan.registered.empty() || plan.primary.empty()) throw std::invalid_argument("incomplete protocol");
    if (request["op"].text() == "register")
      return Json::object({{"id", plan.id}, {"registered", plan.registered}, {"primary", int(plan.primary.size())},
                           {"secondary", int(plan.secondary.size())}, {"replications", int(plan.sample_size)}});
    if (request["op"].text() != "compare") throw std::invalid_argument("unknown protocol operation");
    const auto& result = request["report"];
    protocol::Report report;
    read_design(report, result);
    report.started = result["started"].as_string();
    if (result["reasons"].is_object())
      for (const auto& pair : result["reasons"].as_object()) report.reasons[pair.first] = pair.second.as_string();
    const auto comparison = protocol::compare(plan, report);
    Json deviations = Json::array();
    for (const auto& d : comparison.deviations)
      deviations.push(Json::object({{"item",d.item},{"what",d.what},{"serious",d.serious},{"reason",d.reason}}));
    return Json::object({{"serious",int(comparison.serious)},{"deviations",deviations},{"summary",comparison.summary}});
  });
}
