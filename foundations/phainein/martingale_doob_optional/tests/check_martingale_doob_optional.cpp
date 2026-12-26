#include <cmath>
#include <cstdlib>
#include <iostream>

#include "phainein/martingale_doob_optional.hpp"

static void require(bool cond, const char* msg) {
  if (!cond) {
    std::cerr << "FAIL: " << msg << "\n";
    std::exit(1);
  }
}

int main() {
  using namespace phainein::martingale_doob_optional;
  const auto rep = audit_ftap_and_doob(1.05, 1.25, 0.85, 1.00);
  require(rep.ftap_and_doob_certified, "ftap and doob certified");
  require(std::abs(rep.rn_prob_q - 0.5) < 1e-14, "rn prob q == 1/2");
  require(std::abs(rep.complete_call_price - (0.125 / 1.05)) < 1e-14, "call price == 5/42");
  require(rep.replication_err < 1e-14, "exact replication");
  require(rep.doob_optional_stopping_err < 1e-14, "doob optional stopping exact 0");
  require(rep.incomplete_bid_ask_width > 0.11, "incomplete market interval > 0.11");

  std::cout << "check_martingale_doob_optional passed: q=" << rep.rn_prob_q
            << " call=" << rep.complete_call_price
            << " width=" << rep.incomplete_bid_ask_width << "\n";
  return 0;
}
