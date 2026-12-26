#pragma once

#include <klimax/tasep_matrix_product.hpp>

namespace urban::tasep_corridor_phase_diagram {

struct CorridorTasepReport {
  klimax::tasep_matrix_product::TasepAudit tasep{};
  bool tasep_corridor_certified = false;
};

inline CorridorTasepReport audit_tasep_corridor(double alpha = 0.30, double beta = 0.60, int length_L = 10) {
  CorridorTasepReport rep{};
  rep.tasep = klimax::tasep_matrix_product::audit_tasep_mpa(alpha, beta, length_L);
  rep.tasep_corridor_certified =
      (rep.tasep.current_bounded_by_quarter && rep.tasep.particle_hole_current_err < 1e-13 &&
       rep.tasep.particle_hole_density_err < 1e-13);
  return rep;
}

}  // namespace urban::tasep_corridor_phase_diagram
