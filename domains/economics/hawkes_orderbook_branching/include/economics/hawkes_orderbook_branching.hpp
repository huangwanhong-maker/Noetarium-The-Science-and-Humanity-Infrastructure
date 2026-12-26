#pragma once

#include <phainein/hawkes_self_exciting.hpp>

namespace economics::hawkes_orderbook_branching {

struct OrderbookHawkesReport {
  phainein::hawkes_self_exciting::HawkesAudit hawkes{};
  bool orderbook_hawkes_certified = false;
};

inline OrderbookHawkesReport audit_orderbook_hawkes(double baseline_mu = 2.0,
                                                    double excitation_alpha = 3.0,
                                                    double decay_beta = 5.0) {
  OrderbookHawkesReport rep{};
  rep.hawkes = phainein::hawkes_self_exciting::audit_hawkes_branching(baseline_mu, excitation_alpha, decay_beta);
  rep.orderbook_hawkes_certified =
      (rep.hawkes.subcritical_stationary && rep.hawkes.super_poisson_clustering);
  return rep;
}

}  // namespace economics::hawkes_orderbook_branching
