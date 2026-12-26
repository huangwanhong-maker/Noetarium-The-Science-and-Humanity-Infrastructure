#pragma once

#include <ploke/pagerank_perron_frobenius.hpp>

namespace urban::pagerank_transit_hub_centrality {

struct HubCentralityParams {
  double transfer_damping_alpha{0.8};
};

struct HubCentralityReport {
  ploke::pagerank_perron_frobenius::PageRankResult pr;
  double central_hub_share{0.0};
  double peripheral_feeder_share{0.0};
  double hub_dominance_ratio{0.0};
  bool hub_centrality_certified{false};
};

inline HubCentralityReport analyze_hub_centrality(const HubCentralityParams& p) {
  HubCentralityReport rep{};
  ploke::pagerank_perron_frobenius::PageRankParams pp{};
  pp.damping_alpha = p.transfer_damping_alpha;

  rep.pr = ploke::pagerank_perron_frobenius::analyze_pagerank(pp);
  rep.central_hub_share = rep.pr.pi_exact[0];
  rep.peripheral_feeder_share = rep.pr.pi_exact[3];
  rep.hub_dominance_ratio = rep.pr.hub_to_feeder_ratio;
  rep.hub_centrality_certified = rep.pr.certified;
  return rep;
}

} // namespace urban::pagerank_transit_hub_centrality
