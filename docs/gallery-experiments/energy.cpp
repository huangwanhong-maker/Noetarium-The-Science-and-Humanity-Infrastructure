#include <chemistry/electrochemistry/voltammetry.hpp>
#include <molecular_science/open_shell/uhf.hpp>
#include <fstream>
#include <iomanip>
#include <numbers>

int main() {
  namespace el = molecular_science::electronic;
  namespace os = molecular_science::open_shell;
  namespace ec = chemistry::electrochemistry;
  std::ofstream bond("spin.csv"), cv("scan.csv"), ac("impedance.csv");
  bond << std::setprecision(14) << "distance,restricted,unrestricted,exact,spin,curvature\n";
  os::Options opt;
  opt.mixing_angle = std::numbers::pi / 4;
  for (int j = 0; j <= 165; ++j) {
    double r = 1 + j * .04;
    const auto h = el::sto3g({{1, {}}, {1, {r, 0, 0}}});
    const auto rhf = el::rhf(h);
    auto path = os::frontier_rotation(h, rhf);
    // The stable restricted branch is known up to its spin instability.
    auto u = os::uhf(h, 0, path.curvature() < 0 ? opt : os::Options{});
    bond << r * el::bohr_nm * 10 << ',' << rhf.energy << ',' << u.energy << ',' << el::two_electron_ci(h) << ','
         << u.spin_squared << ',' << path.curvature() << '\n';
  }
  cv << std::setprecision(12) << "rate,potential,current\n";
  ac << std::setprecision(12) << "rate,frequency,real,imaginary\n";
  for (double k : {.01, .0001, .00001}) {
    ec::RedoxCouple c;
    c.rate = k;
    ec::KineticScan cell(c, .0006, 1200, .25);
    for (int step = 1; step <= 4000; ++step) {
      auto p = cell.step(.00025 * std::abs(step - 2000) - .25, .0025);
      if (step % 4 == 0) cv << k << ',' << p.applied << ',' << p.current << '\n';
    }
    c.resistance = .001;
    c.capacitance = .25;
    c.bulk_reduced = 1;
    for (int j = 0; j <= 220; ++j) {
      double hz = std::pow(10., -1. + j * .03);
      auto z = ec::impedance(c, 2 * std::numbers::pi * hz, .0006);
      ac << k << ',' << hz << ',' << z.real() << ',' << z.imag() << '\n';
    }
  }
  return !(bond && cv && ac);
}
