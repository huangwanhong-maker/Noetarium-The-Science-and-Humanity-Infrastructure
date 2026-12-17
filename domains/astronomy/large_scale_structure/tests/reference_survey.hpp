// Illustrative inputs shared by the independent CCL comparison and the gallery.
#pragma once

#include <cmath>
#include <stdexcept>
#include <vector>

#include <astronomy/large_scale_structure/joint_lensing.hpp>
#include "fixtures.hpp"

namespace reference_survey {
namespace ac = astronomy::cosmology;
namespace ls = astronomy::large_scale_structure;

inline ac::Contents contents() {
  ac::Contents c;
  c.h = .7;
  c.baryons = .05 * .49;
  c.cold_matter = .25 * .49;
  c.massive = 0;
  c.neutrino_mass = 0;
  c.tilt = .96;
  return c;
}

inline ls::MatterHistory history(std::size_t epochs = 32, ac::Clumping method = ac::Clumping::halofit) {
  const auto c = contents();
  const physis::gravitation::Growth growth(ac::universe(c), .3);
  auto in = fixture("ccl-linear.txt");
  std::vector<double> k, today, z;
  for (double x, p; in >> x >> p;) { k.push_back(x); today.push_back(p); }
  if (k.size() != 512 || epochs < 1) throw std::runtime_error("invalid linear reference grid");
  ac::MatterPowers powers;
  for (std::size_t i = 0; i <= epochs; ++i) {
    const double redshift = 2. * i / epochs;
    z.push_back(redshift);
    auto values = today;
    const double d = growth.factor(1 / (1 + redshift));
    for (double& v : values) v *= d * d;
    powers.matter.emplace_back(k, values);
  }
  return ls::nonlinear_history(c, z, powers, k, method);
}

inline ls::SourceBin population(double lo, double hi, int bins) {
  std::vector<double> edges, n;
  for (int i = 0; i <= bins; ++i) {
    edges.push_back(lo + (hi - lo) * i / bins);
    const double t = (i + .5) / bins;
    if (i < bins) n.push_back(std::pow(t * (1 - t), 2));
  }
  return ls::SourceBin(edges, n);
}

inline ls::JointLensing sky(int bins = 96) {
  using Type = ls::ProjectedField::Type;
  const auto lens = population(.2, .8, bins), source = population(.3, 1.7, bins);
  // CCL uses C1 = 5e−14 in its critical density convention.
  const ls::Alignment ia{1.2, .8, .62, 5e-14 * 2.77536627e11};
  return ls::JointLensing(contents(), {{lens, Type::counts, 1.6, .65}, {source, Type::shape},
                                      {source, Type::shape, 1, .4, ia}});
}
}  // namespace reference_survey
