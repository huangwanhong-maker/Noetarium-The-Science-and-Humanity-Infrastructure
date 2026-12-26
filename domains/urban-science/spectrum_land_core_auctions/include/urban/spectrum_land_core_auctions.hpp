#pragma once

#include <hermeneia/vickrey_combinatorial_core.hpp>

namespace urban::spectrum_land_core_auctions {

struct LandCoreAuctionReport {
  hermeneia::vickrey_combinatorial_core::CoreAuctionAudit core_auction{};
  bool land_core_certified = false;
};

inline LandCoreAuctionReport audit_land_core_auctions(double v_local = 6.0, double v_bundle = 10.0) {
  LandCoreAuctionReport rep{};
  rep.core_auction = hermeneia::vickrey_combinatorial_core::audit_core_selecting_auction(v_local, v_bundle);
  rep.land_core_certified =
      (rep.core_auction.nearest_vcg_in_core && rep.core_auction.core_blocking_deficit == 0.0 &&
       rep.core_auction.vcg_collapse_at_equal_v == 0.0);
  return rep;
}

}  // namespace urban::spectrum_land_core_auctions
