
// Single-molecule command-line calculator. See examples/README.md for the model assumptions.
#include <molecular_science/dynamics/integrate.hpp>
#include <molecular_science/geometry/stationary.hpp>
#include <molecular_science/mechanics/water.hpp>
#include <molecular_science/open_shell/surface.hpp>
#include <molecular_science/quantum_dynamics/born_oppenheimer.hpp>
#include <molecular_science/thermochemistry/ideal_gas.hpp>

#include <charconv>
#include <fstream>
#include <iostream>
#include <functional>
#include <optional>
#include <string_view>
namespace ms = molecular_science;
namespace geo = ms::geometry;
namespace md = ms::dynamics;
namespace mm = ms::mechanics;
namespace qd = ms::quantum_dynamics;
namespace thermo = ms::thermochemistry;

namespace {
struct Options {
  std::string method;
  int charge = 0;
  std::optional<int> spin;
  std::optional<double> mixing;
  std::optional<unsigned> degeneracy;
  bool relax = false, forces = false, modes = false;
  double temperature = 0;
  unsigned symmetry = 0;
  std::size_t steps = 0;
  double dt = 0, initial_temperature = 0;
  unsigned seed = 0;
};
template <class T> T number(std::string_view arg) {
  if (arg.starts_with("+")) {
    arg.remove_prefix(1);
    if (arg.empty() || arg.front() == '-' || arg.front() == '+') throw std::invalid_argument("invalid sign");
  }
  T v{};
  auto [end, err] = std::from_chars(arg.data(), arg.data() + arg.size(), v);
  if (err != std::errc{} || end != arg.data() + arg.size() || !std::isfinite(double(v)))
    throw std::invalid_argument("invalid number");
  return v;
}
Options parse(int argc, char** argv) {
  Options opt{argv[1]};
  for (int i = 3; i < argc; ++i) {
    auto next = [&]() {
      if (++i >= argc) throw std::invalid_argument("missing argument");
      return argv[i];
    };
    const std::string_view flag = argv[i];
    if (flag == "--charge")
      opt.charge = number<int>(next());
    else if (flag == "--spin")
      opt.spin = number<int>(next());
    else if (flag == "--mix")
      opt.mixing = number<double>(next());
    else if (flag == "--degeneracy")
      opt.degeneracy = number<unsigned>(next());
    else if (flag == "--forces")
      opt.forces = true;
    else if (flag == "--modes")
      opt.modes = true;
    else if (flag == "--relax")
      opt.relax = true;
    else if (flag == "--thermo") {
      opt.temperature = number<double>(next());
      opt.symmetry = number<unsigned>(next());
      opt.modes = true;
      if (opt.temperature <= 0 || !opt.symmetry) throw std::invalid_argument("expected temperature and symmetry number");
    } else if (flag == "--md") {
      opt.steps = number<std::size_t>(next());
      opt.dt = number<double>(next());
      opt.initial_temperature = number<double>(next());
      opt.seed = number<unsigned>(next());
      if (!opt.steps || opt.dt <= 0 || opt.initial_temperature < 0)
        throw std::invalid_argument("invalid dynamics parameters");
    } else
      throw std::invalid_argument("unrecognized option " + std::string(flag));
  }
  const bool open = opt.method == "uhf" || opt.method == "ump2";
  if (open != opt.spin.has_value() || (!open && opt.mixing))
    throw std::invalid_argument("uhf and ump2 require --spin, only these methods accept --spin and --mix");
  if (opt.degeneracy && (!opt.temperature || !*opt.degeneracy))
    throw std::invalid_argument("positive --degeneracy requires --thermo");
  if (open && opt.temperature && !opt.degeneracy)
    throw std::invalid_argument("unrestricted thermochemistry requires an explicit electronic --degeneracy");
  return opt;
}
void coordinates(std::ostream& output, const geo::Positions& x) {
  output << "[";
  for (std::size_t i = 0; i < x.size(); ++i)
    output << (i ? "," : "") << "[" << x[i].x << "," << x[i].y << "," << x[i].z << "]";
  output << "]";
}
void run(const Options& opt, geo::Structure s) {
  auto& x = s.positions;
  auto masses = s.masses();
  std::optional<mm::ForceField> classical;
  std::optional<qd::BornOppenheimer> electronic;
  std::optional<ms::open_shell::Surface> unrestricted;
  if (opt.spin) {
    ms::open_shell::Options options;
    options.mixing_angle = opt.mixing.value_or(0);
    unrestricted.emplace(s.elements, *opt.spin, opt.charge, opt.method == "ump2", options);
  } else if (opt.method == "tip3p") {
    if (opt.charge || s.elements.size() % 3) throw std::invalid_argument("TIP3P expects neutral O H H triplets");
    for (std::size_t i = 0; i < x.size(); ++i)
      if (s.elements[i] != (i % 3 == 0 ? 8 : 1)) throw std::invalid_argument("TIP3P requires explicit O H H order");
    classical.emplace(mm::flexible_tip3p(x.size() / 3));
  } else {
    qd::Method method;
    if (opt.method == "rhf")
      method = qd::Method::rhf;
    else if (opt.method == "mp2")
      method = qd::Method::mp2;
    else if (opt.method == "ci")
      method = qd::Method::ci;
    else if (opt.method == "lda")
      method = qd::Method::rks;
    else
      throw std::invalid_argument("unknown energy model");
    electronic.emplace(s.elements, method, opt.charge);
  }
  auto field = [&](const geo::Positions& p) {
    if (unrestricted) return (*unrestricted)(p);
    return electronic ? (*electronic)(p) : (*classical)(p);
  };
  auto energy = [&]() {
    if (unrestricted) return unrestricted->energy(x);
    return electronic ? electronic->energy(x) : (*classical)(x).energy;
  };
  std::ostringstream json;
  json << std::setprecision(14) << "{\n  \"model\": \"" << opt.method << "\",\n  \"charge_e\": " << opt.charge;
  if (opt.relax) {
    const auto start = energy();
    if (!std::isfinite(start)) throw std::runtime_error("invalid initial energy");
    auto fit = geo::minimise(field, x, .005, 500, !classical ? .0005 : .003);
    if (!fit.converged) throw std::runtime_error("minimization failed to converge");
    x = fit.positions;
    json << ",\n  \"initial_kj_mol\": " << start << ",\n  \"relaxation_iterations\": " << fit.iterations;
  }
  const double e = energy();
  if (!std::isfinite(e)) throw std::runtime_error("invalid energy");
  json << ",\n  \"potential_kj_mol\": " << e;
  if (!classical)
    json << ",\n  \"basis\": \"STO-3G\",\n  \"total_hartree\": " << e / geo::hartree_kj_mol;
  else {
    const auto t = classical->detailed(x).terms;
    json << ",\n  \"terms_kj_mol\": {\"stretch\": " << t.bonds << ", \"bend\": " << t.angles
         << ", \"coulomb\": " << t.coulomb << ", \"lj\": " << t.lj << "}";
  }
  if (unrestricted) {
    const auto hf = unrestricted->solve(x);
    json << ",\n  \"uhf\": {\"spin_difference\": " << *opt.spin << ", \"alpha_electrons\": " << hf.alpha.occupied
         << ", \"beta_electrons\": " << hf.beta.occupied << ", \"spin_squared\": " << hf.spin_squared
         << ", \"spin_contamination\": " << hf.spin_contamination << ", \"hartree\": " << hf.energy
         << ", \"iterations\": " << hf.iterations << ", \"residual\": " << hf.residual << ", \"mulliken_spin\": [";
    for (std::size_t i = 0; i < hf.spin_populations.size(); ++i)
      json << (i ? "," : "") << hf.spin_populations[i];
    json << "]}";
    if (opt.method == "ump2") json << ",\n  \"correlation_hartree\": " << e / geo::hartree_kj_mol - hf.energy;
  }
  json << ",\n  \"positions_nm\": ";
  coordinates(json, x);
  if (opt.forces) {
    json << ",\n  \"forces_kj_mol_nm\": ";
    coordinates(json, field(x).forces);
  }
  if (opt.modes) {
    const auto vib = geo::vibrations(field, x, masses, 5e-5);
    if (vib.max_force > .02) throw std::runtime_error("modes require a stationary geometry, try --relax");
    json << ",\n  \"wavenumbers_cm_inverse\": [";
    std::vector<double> nu;
    for (auto& mode : vib.modes) {
      json << (nu.empty() ? "" : ",") << mode.wavenumber;
      nu.push_back(mode.wavenumber);
    }
    json << "],\n  \"zpe_kj_mol\": " << vib.zpe;
    if (opt.temperature) {
      auto molecule = thermo::from_modes(masses, geo::inertia(x, masses), nu, opt.symmetry);
      molecule.electronic.front().degeneracy = opt.degeneracy.value_or(1);
      molecule.electronic_energy = e * 1000;
      auto gas = thermo::ideal_gas(molecule, opt.temperature);
      json << ",\n  \"ideal_gas\": {\"temperature_k\": " << gas.temperature
           << ", \"electronic_degeneracy\": " << molecule.electronic.front().degeneracy
           << ", \"pressure_pa\": " << gas.pressure << ", \"enthalpy_kj_mol\": " << gas.enthalpy / 1000
           << ", \"entropy_j_mol_k\": " << gas.entropy << ", \"gibbs_kj_mol\": " << gas.gibbs / 1000
           << ", \"cp_j_mol_k\": " << gas.cp << "}";
    }
  }
  if (opt.steps) {
    std::mt19937_64 rng(opt.seed);
    md::State state{x, md::maxwell(masses, opt.initial_temperature, rng), masses};
    double initial = 0, drift = 0;
    auto last = md::verlet(state, field, {opt.dt}, opt.steps, [&](auto step, const auto&, md::Energy value) {
      if (!step) initial = value.total();
      const double change = std::abs(value.total() - initial);
      if (!std::isfinite(change)) throw std::overflow_error("energy change overflow");
      drift = std::max(drift, change);
    });
    json << ",\n  \"nve\": {\"steps\": " << opt.steps << ", \"duration_ps\": " << state.time
         << ", \"initial_total_kj_mol\": " << initial << ", \"final_total_kj_mol\": " << last.total()
         << ", \"max_abs_energy_change_kj_mol\": " << drift << ", \"final_positions_nm\": ";
    coordinates(json, state.x);
    json << "}";
  }
  std::cout << json.str() << "\n}\n";
}
} // namespace
int main(int argc, char** argv) {
  if (argc < 3 || std::string_view(argv[1]) == "--help") {
    std::cout << "chemistry_energy {rhf|mp2|ci|lda|uhf|ump2|tip3p} FILE.xyz [--charge N] [--spin N [--mix RAD]] [--relax] "
                 "[--forces] [--modes] "
              << "[--thermo K SYMMETRY [--degeneracy N]] [--md STEPS DT_PS K SEED]\n";
    return argc == 2 && std::string_view(argv[1]) == "--help" ? 0 : 2;
  }
  try {
    auto opt = parse(argc, argv);
    std::ifstream f(argv[2]);
    if (!f) throw std::invalid_argument("cannot open input file");
    auto structure = geo::read_xyz(f);
    if (f >> std::ws && !f.eof()) throw std::invalid_argument("provide exactly one XYZ frame");
    run(opt, std::move(structure));
  } catch (const std::exception& err) {
    std::cerr << "chemistry_energy: " << err.what() << "\n";
    return 1;
  }
}
