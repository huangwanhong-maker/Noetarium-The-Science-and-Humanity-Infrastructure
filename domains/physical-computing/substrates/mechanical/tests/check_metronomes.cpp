// Checks of metronomes on a rolling platform (metronomes.hpp), with the declared desk-metronome parameters.
//
// - One metronome on a fixed base (a platform of 1e12 kg) settles on the van der Pol limit cycle of amplitude 2θ₀
//   (within 1e−3: corrections of order (μ/ω₀)² and θ₀²).
// - Without escapement or friction the energy is conserved (1e−9 relative over 50 s of swings of 0.3 rad,
//   Runge–Kutta at 1 ms, its drift of order (hω)⁴ per radian of phase), and
//   with the escapement on a friction-free platform the horizontal momentum is conserved (1e−9 relative: P is not
//   linear in the state, so the integrator keeps it only to its order).
// - Two metronomes released at rest a little out of phase (angles 2θ₀ and θ₀) lock in phase (the difference of
//   their angles below 1e−6 of the amplitude after 600 s) and swing at ω_in = √(m g r/(I − N m²r²/(M + Nm)))
//   (1e−3 relative: the anharmonic and escapement corrections).
// - Released in exact anti-phase they stay so, the platform exactly still, and swing at ω₀ = √(m g r/I) (1e−3).
// - Both states attract: released a quarter period apart they lock in anti-phase (correlation below −0.999); and
//   friction on a light platform (c = 0.5 kg/s, M = 0.2 kg) turns the near in-phase release to anti-phase.

#include <cmath>
#include <cstdio>

#include <calx/verification/check.hpp>
#include <physical_computing/mechanical/metronomes.hpp>

using calx::verification::Suite;
namespace mech = physical_computing::mechanical;

namespace {
double correlation(mech::Metronomes& m, double dt) {
  double s11 = 0, s22 = 0, s12 = 0;
  for (int i = 0; i < 5000; i++) {
    m.run(dt, dt);
    s11 += m.angle(0) * m.angle(0), s22 += m.angle(1) * m.angle(1), s12 += m.angle(0) * m.angle(1);
  }
  return s12 / std::sqrt(s11 * s22);
}
}  // namespace

int main() {
  Suite s;
  const double dt = 0.004;
  const mech::MetronomeParameters p;  // declared: m = 0.05 kg, r = 0.05 m, I = 2.5e-4 kg m², M = 0.2 kg, θ₀ = 0.02 rad

  {
    mech::MetronomeParameters q = p;
    q.count = 1, q.platform = 1e12;
    mech::Metronomes one(q);
    one.set(0, 0.001, 0);
    one.run(200, dt);
    double amp = 0;
    for (int i = 0; i < 1000; i++) one.run(dt, dt), amp = std::max(amp, std::abs(one.angle(0)));
    s.check("one metronome settles at the van der Pol amplitude 2 theta0 (relative)", std::abs(amp / (2 * q.theta0) - 1), 1e-3);
  }
  {
    mech::MetronomeParameters q = p;
    q.escapement = false;
    mech::Metronomes m(q);
    m.set(0, 0.3, 0), m.set(1, -0.1, 1.0);
    const double E0 = m.energy();
    m.run(50, 0.001);
    s.check("without escapement or friction the energy is conserved (relative)", std::abs(m.energy() / E0 - 1), 1e-9);
  }
  {
    mech::Metronomes m(p);
    m.set(0, 0.04, 0), m.set(1, 0.0, 0.4);
    const double P0 = m.momentum();
    m.run(50, dt);
    s.check("with the escapement the momentum is conserved (relative)", std::abs(m.momentum() / P0 - 1), 1e-9);
  }
  {
    mech::Metronomes m(p);
    m.set(0, 2 * p.theta0, 0), m.set(1, p.theta0, 0);
    m.run(600, dt);
    double diff = 0;
    for (int i = 0; i < 2000; i++) m.run(dt, dt), diff = std::max(diff, std::abs(m.angle(0) - m.angle(1)));
    s.check("released a little out of phase they lock in phase (|theta1 - theta2| / amplitude)", diff / (2 * p.theta0), 1e-6);
    const double w = m.measure_frequency(0, 50, dt);
    s.check("and swing at the in-phase frequency (relative)", std::abs(w / m.in_phase_frequency() - 1), 1e-3);
    std::printf("      in phase: %.5f rad/s (closed form %.5f; fixed base %.5f)\n", w, m.in_phase_frequency(), m.fixed_frequency());
  }
  {
    mech::Metronomes m(p);
    m.set(0, 2 * p.theta0, 0), m.set(1, -2 * p.theta0, 0);
    m.run(200, dt);
    const double w = m.measure_frequency(0, 50, dt);
    s.check("released in anti-phase they swing at the fixed-base frequency (relative)", std::abs(w / m.fixed_frequency() - 1), 1e-3);
    s.check("with the platform exactly still", std::abs(m.position()) + std::abs(m.velocity()), 0.0);
  }
  {
    mech::Metronomes m(p);
    const double w0 = m.fixed_frequency();
    m.set(0, 2 * p.theta0, 0), m.set(1, 0, 2 * p.theta0 * w0);
    m.run(600, dt);
    s.require("released a quarter period apart they lock in anti-phase (both states attract)", correlation(m, dt) < -0.999);

    mech::MetronomeParameters q = p;
    q.friction = 0.5;
    mech::Metronomes f(q);
    f.set(0, 2 * p.theta0, 0), f.set(1, p.theta0, 0);
    f.run(600, dt);
    s.require("friction on a light platform turns the near in-phase release to anti-phase", correlation(f, dt) < -0.999);
  }

  return s.done();
}
