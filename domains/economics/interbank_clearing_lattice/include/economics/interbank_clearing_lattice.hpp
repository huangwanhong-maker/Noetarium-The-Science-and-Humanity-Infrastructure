#pragma once

#include <ploke/eisenberg_noe_lattice.hpp>

namespace economics::interbank_clearing_lattice {

struct InterbankClearingReport {
  ploke::eisenberg_noe_lattice::EisenbergNoeAudit clearing{};
  bool clearing_lattice_certified = false;
};

inline InterbankClearingReport audit_interbank_clearing(double bank0_cash_e0 = 1.0, double interbank_share = 0.50) {
  InterbankClearingReport rep{};
  rep.clearing = ploke::eisenberg_noe_lattice::audit_eisenberg_noe(bank0_cash_e0, interbank_share);
  rep.clearing_lattice_certified = rep.clearing.tarski_unique_clearing;
  return rep;
}

}  // namespace economics::interbank_clearing_lattice
