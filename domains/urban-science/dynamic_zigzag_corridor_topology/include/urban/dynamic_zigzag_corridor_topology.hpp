#pragma once

#include <ploke/zigzag_persistence_modules.hpp>

namespace urban::dynamic_zigzag_corridor_topology {

struct ZigzagCorridorReport {
  ploke::zigzag_persistence_modules::ZigzagPersistenceAudit zigzag{};
  bool zigzag_corridor_certified = false;
};

inline ZigzagCorridorReport audit_zigzag_corridor(int chord_present = 1) {
  ZigzagCorridorReport rep{};
  rep.zigzag = ploke::zigzag_persistence_modules::audit_zigzag_persistence(chord_present);
  rep.zigzag_corridor_certified = rep.zigzag.zigzag_certified;
  return rep;
}

}  // namespace urban::dynamic_zigzag_corridor_topology
