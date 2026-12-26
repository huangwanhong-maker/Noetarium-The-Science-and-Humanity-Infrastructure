#pragma once

#include <ploke/berry_phase_ssh_band.hpp>

namespace urban::topological_edge_transit_modes {

struct EdgeTransitBandReport {
  ploke::berry_phase_ssh_band::SshBandAudit ssh{};
  bool edge_transit_certified = false;
};

inline EdgeTransitBandReport audit_edge_transit_band(double intra_v = 1.0, double inter_w = 2.0) {
  EdgeTransitBandReport rep{};
  rep.ssh = ploke::berry_phase_ssh_band::audit_ssh_band(intra_v, inter_w);
  rep.edge_transit_certified = rep.ssh.topological_edge_protected;
  return rep;
}

}  // namespace urban::topological_edge_transit_modes
