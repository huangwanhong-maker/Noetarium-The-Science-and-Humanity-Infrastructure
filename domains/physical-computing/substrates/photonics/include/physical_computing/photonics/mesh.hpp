// A programmable mesh of Mach–Zehnder interferometers with thermo-optic phase shifters, computing any unitary map of
// N optical modes and, with a column of attenuators between two meshes, any matrix by its singular value
// decomposition (substrates/photonics/README.md, simulator 1).
//
// The model. A unitary target is factorised into Clements's rectangle (Clements et al. 2016) by physis::optics; a
// general target A = W Σ V† into mesh(V†), attenuators σ_j/σ_max and mesh(W), the gain σ_max applied outside
// (Miller 2013; Shen et al. 2017 built such a mesh on silicon). The realised matrix is computed from each element's
// realised phases, couplers and transmission (physis::optics::transfer_with). Inputs are field amplitudes in √W,
// outputs detected powers in W.
//
// Non-idealities, each switchable (MeshNonidealities):
// - insertion loss per interferometer, in dB, idle positions balanced (dummy waveguides);
// - phase quantisation: each phase is set by a converter of b bits, a step 2π/2^b;
// - thermal crosstalk: a heater's phase leaks a declared fraction κ into the heaters of the same kind in the
//   neighbouring interferometers of its column (modes m ± 2), optionally compensated by solving the linear system of
//   commands, with every command kept non-negative (a heater only heats) by adding whole turns;
// - fabrication: each coupler's splitting angle and each shifter's phase drawn about their design at reset(seed),
//   from calx's keyed streams.
// The output screen of phases has no crosstalk (its heaters stand apart; declared).
//
// Energy (declared device figures, MeshDevice, each with its source or marked declared):
// - holding the phases: a thermo-optic heater's power is linear in its phase, P = P_π φ/π; the mesh's holding
//   power is the sum over heaters of their commands, and the energy per matrix–vector product is that power over the
//   symbol rate;
// - the light: each output detector must receive the photons that b effective bits need (physis::optics::detection,
//   shot-limited direct detection), divided by the mesh's transmission and the laser's wall-plug efficiency;
//   conversion (DAC, ADC) is counted in conversion_wall.hpp, not here.
//
// Limits: one wavelength; no back-reflections or polarisation; the heaters' thermal time constant (microseconds) is
// not modelled, so a reprogramming is instantaneous; the attenuators are ideal; crosstalk only between nearest
// neighbours of a column; the phases are periodic, so a heater command is taken in [0, 2π) before compensation.
//
// Checks: tests/check_mesh.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <numbers>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/random/stream.hpp>

#include <physis/optics/detection.hpp>
#include <physis/optics/unitary_meshes.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::photonics {

namespace po = physis::optics;

struct MeshDevice {
  double p_pi = 10e-3;             // W per π of phase: declared, the low end of ch30's 10–25 mW per π
  double symbol_rate = 10e9;       // 1/s: declared (ch33's 10 GHz)
  double element_loss_db = 0.1;    // dB per interferometer: declared, within ch30's 0.05–0.30 dB
  double wavelength = 1.55e-6;     // m
  double laser_efficiency = 0.2;   // wall-plug: declared, within ch33's 0.15–0.35
  double detector_efficiency = 0.8;  // declared
};

struct MeshNonidealities {
  bool loss = false;
  int phase_bits = 0;               // 0: continuous phases
  double crosstalk = 0;             // κ: the fraction of a heater's phase reaching each neighbour of its column
  bool compensate_crosstalk = false;
  double splitter_error = 0;        // rad (sd), drawn at reset
  double phase_error = 0;           // rad (sd), drawn at reset
};

class InterferometerMesh : public runtime::Backend {
 public:
  InterferometerMesh(const po::ComplexMatrix& target, MeshDevice device = {}, MeshNonidealities non = {}) : target_(target), dev_(device), non_(non) {
    const std::size_t n = target.rows;
    if (n < 2 || target.cols != n) throw std::invalid_argument("physical_computing::photonics::InterferometerMesh: a square target of order 2 or more");
    unitary_ = po::unitarity_defect(target) < 1e-10;
    if (unitary_) {
      meshes_.push_back(po::clements(target));
      gain_ = 1;
      attenuation_.assign(n, 1);
    } else {
      const auto d = po::svd(target);
      gain_ = d.sigma[0];
      if (!(gain_ > 0)) throw std::invalid_argument("physical_computing::photonics::InterferometerMesh: a non-zero target");
      meshes_.push_back(po::clements(po::adjoint(d.v)));
      meshes_.push_back(po::clements(d.w));
      attenuation_.resize(n);
      for (std::size_t i = 0; i < n; i++) attenuation_[i] = d.sigma[i] / gain_;
    }
    input_.assign(n, 0);
    reset(0);
  }

  std::size_t modes() const { return target_.rows; }
  std::size_t interferometers() const {
    std::size_t k = 0;
    for (const auto& m : meshes_) k += m.elements.size();
    return k;
  }
  std::size_t depth() const {
    std::size_t d = 0;
    for (const auto& m : meshes_) d += po::depth(m);
    return d;
  }
  bool unitary_target() const { return unitary_; }
  const std::vector<po::Mesh>& meshes() const { return meshes_; }

  // The matrix the device realises (gain included).
  po::ComplexMatrix realised() const {
    po::ComplexMatrix m = realise(0);
    if (meshes_.size() == 2) {
      for (std::size_t i = 0; i < m.rows; i++)
        for (std::size_t j = 0; j < m.cols; j++) m(i, j) *= attenuation_[i];
      m = realise(1) * m;
    }
    for (auto& v : m.a) v *= gain_;
    return m;
  }
  // F for a unitary target; for a general one, 1 − ‖realised − target‖_F/‖target‖_F.
  double fidelity() const {
    const auto r = realised();
    if (unitary_) return po::fidelity(target_, r);
    po::ComplexMatrix d = r;
    for (std::size_t k = 0; k < d.a.size(); k++) d.a[k] -= target_.a[k];
    return 1 - po::frobenius(d) / po::frobenius(target_);
  }

  // The heaters' commands (rad, non-negative) of mesh k: two per interferometer (θ then φ), then one per output.
  const std::vector<double>& commands(std::size_t k) const { return commands_.at(k); }
  // The holding power of all heaters, W.
  double holding_power() const {
    double s = 0;
    for (const auto& c : commands_)
      for (double v : c) s += v;
    return dev_.p_pi * s / std::numbers::pi;
  }
  double holding_energy_per_product() const { return holding_power() / dev_.symbol_rate; }
  // The power transmission of the mesh's insertion loss (balanced): t^{2·depth}.
  double transmission() const { return non_.loss ? std::pow(10.0, -dev_.element_loss_db * static_cast<double>(depth()) / 10) : 1.0; }
  // The power transmission for an isotropic input (E|x_j|² equal): the insertion loss, and for a general matrix the
  // attenuators' mean Σσ_j²/(N σ_max²).
  double matrix_transmission() const {
    double a = 0;
    for (double v : attenuation_) a += v * v;
    return transmission() * a / static_cast<double>(modes());
  }
  // The wall-plug optical energy per matrix–vector product for b effective bits at every output, shot limited
  // (an output that receives its mean share of the light).
  double optical_energy_per_product(double bits) const {
    const double at_detector = po::energy_for_bits_direct(bits, dev_.wavelength, dev_.detector_efficiency);
    return static_cast<double>(modes()) * at_detector / (matrix_transmission() * dev_.laser_efficiency);
  }

  // --- Backend ---
  runtime::TargetDescription describe() const override {
    runtime::TargetDescription d;
    d.family = "photonics", d.substrate = "interferometer mesh";
    d.accepts = {tasks::Kind::function};
    for (std::size_t i = 0; i < modes(); i++) d.inputs.push_back({"input field amplitude " + std::to_string(i), "W^(1/2)"});
    for (std::size_t i = 0; i < modes(); i++) d.outputs.push_back({"output power " + std::to_string(i), "W"});
    d.time_scale = 1 / dev_.symbol_rate;
    d.power = holding_power();
    d.materials.materials = {{"silicon metal", "waveguides (silicon on insulator)"},
                             {"silica", "cladding and buried oxide"},
                             {"titanium metal", "titanium nitride heaters"},
                             {"germanium", "photodetectors"},
                             {"indium", "the laser (indium phosphide)"},
                             {"phosphorus", "the laser (indium phosphide)"}};
    d.materials.hazards = {"laser radiation at 1550 nm: an eye hazard by its class (IEC 60825-1)"};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::neither;
    d.model = "Clements's rectangle of Mach–Zehnder interferometers, two meshes and attenuators for a general matrix (physis::optics; Clements et al. 2016; Miller 2013)";
    d.limits = {"one wavelength, no reflections or polarisation", "heaters' thermal dynamics not modelled", "nearest-neighbour crosstalk only", "ideal attenuators"};
    return d;
  }
  void reset(std::uint64_t seed) override {
    seed_ = seed, time_ = 0;
    std::fill(input_.begin(), input_.end(), 0.0);
    program();
  }
  void apply(std::span<const double> inputs, double duration) override {
    if (inputs.size() != modes()) throw std::invalid_argument("physical_computing::photonics::InterferometerMesh::apply: one amplitude per mode");
    std::copy(inputs.begin(), inputs.end(), input_.begin());
    time_ += duration;
  }
  std::vector<double> read() const override {
    std::vector<po::Complex> x(input_.begin(), input_.end());
    const auto y = po::apply(realised_, x);
    std::vector<double> out(y.size());
    for (std::size_t i = 0; i < y.size(); i++) out[i] = std::norm(y[i]);
    return out;
  }
  double time() const override { return time_; }
  runtime::Provenance provenance() const override {
    runtime::Provenance p;
    p.family = "photonics", p.substrate = "interferometer mesh", p.model = describe().model, p.version = "1", p.seed = seed_;
    p.conditions = {{"phase bits", static_cast<double>(non_.phase_bits)}, {"crosstalk", non_.crosstalk}, {"loss dB per element", non_.loss ? dev_.element_loss_db : 0.0}};
    return p;
  }

 private:
  static double wrap(double p) {
    double r = std::fmod(p, 2 * std::numbers::pi);
    return r < 0 ? r + 2 * std::numbers::pi : r;
  }
  double quantise(double p) const {
    if (non_.phase_bits <= 0) return p;
    const double step = 2 * std::numbers::pi / std::exp2(non_.phase_bits);
    return wrap(std::round(p / step) * step);
  }
  // The heaters of mesh k that neighbour each heater (same kind, same layer, modes m ± 2).
  std::vector<std::vector<std::size_t>> neighbours(std::size_t k) const {
    const auto& m = meshes_[k];
    const auto lay = po::layers(m);
    const std::size_t e = m.elements.size();
    std::vector<std::vector<std::size_t>> nb(2 * e + m.modes);
    for (std::size_t a = 0; a < e; a++)
      for (std::size_t b = 0; b < e; b++)
        if (a != b && lay[a] == lay[b] && (m.elements[a].mode + 2 == m.elements[b].mode || m.elements[b].mode + 2 == m.elements[a].mode))
          nb[2 * a].push_back(2 * b), nb[2 * a + 1].push_back(2 * b + 1);
    return nb;
  }
  // The phases realised by commands c under crosstalk κ: φ = c + κ Σ_neighbours c.
  std::vector<double> heated(const std::vector<double>& c, const std::vector<std::vector<std::size_t>>& nb) const {
    std::vector<double> p = c;
    if (non_.crosstalk > 0)
      for (std::size_t h = 0; h < c.size(); h++)
        for (auto j : nb[h]) p[h] += non_.crosstalk * c[j];
    return p;
  }
  void program() {
    calx::random::Stream z(seed_, 0x9a07, 1, 0);
    commands_.clear(), realisations_.clear(), outputs_.clear();
    for (std::size_t k = 0; k < meshes_.size(); k++) {
      const auto& m = meshes_[k];
      const std::size_t e = m.elements.size(), h = 2 * e + m.modes;
      std::vector<double> want(h);
      for (std::size_t a = 0; a < e; a++) want[2 * a] = wrap(m.elements[a].theta), want[2 * a + 1] = wrap(m.elements[a].phi);
      for (std::size_t i = 0; i < m.modes; i++) want[2 * e + i] = wrap(m.output_phases[i]);
      for (auto& v : want) v = quantise(v);
      const auto nb = neighbours(k);
      std::vector<double> c = want;
      if (non_.crosstalk > 0 && non_.compensate_crosstalk) c = compensated(want, nb);
      commands_.push_back(c);
      const auto p = heated(c, nb);
      std::vector<po::ElementRealisation> r(e);
      const double t = non_.loss ? std::pow(10.0, -dev_.element_loss_db / 20) : 1.0;
      for (std::size_t a = 0; a < e; a++) {
        r[a].theta = p[2 * a] + (non_.phase_error > 0 ? non_.phase_error * z.normal() : 0.0);
        r[a].phi = p[2 * a + 1] + (non_.phase_error > 0 ? non_.phase_error * z.normal() : 0.0);
        if (non_.splitter_error > 0) r[a].alpha1 += non_.splitter_error * z.normal(), r[a].alpha2 += non_.splitter_error * z.normal();
        r[a].amplitude = t;
      }
      std::vector<double> out(m.modes);
      for (std::size_t i = 0; i < m.modes; i++) out[i] = p[2 * e + i] + (non_.phase_error > 0 ? non_.phase_error * z.normal() : 0.0);
      realisations_.push_back(r), outputs_.push_back(out);
    }
    realised_ = realised();
  }
  // Commands c ≥ 0 with (I + κN) c = want + 2π n for whole n: solved, then whole turns added where c < 0.
  std::vector<double> compensated(std::vector<double> want, const std::vector<std::vector<std::size_t>>& nb) const {
    const std::size_t h = want.size();
    calx::linalg::Matrix K(h);
    for (std::size_t i = 0; i < h; i++) {
      K(i, i) = 1;
      for (auto j : nb[i]) K(i, j) += non_.crosstalk;
    }
    std::vector<double> c;
    for (int it = 0; it < 64; it++) {
      c = solve_vector(K, want);
      bool ok = true;
      for (std::size_t i = 0; i < h; i++)
        if (c[i] < 0) want[i] += 2 * std::numbers::pi, ok = false;
      if (ok) return c;
    }
    throw std::runtime_error("physical_computing::photonics::InterferometerMesh: crosstalk compensation found no non-negative commands");
  }
  static std::vector<double> solve_vector(const calx::linalg::Matrix& K, const std::vector<double>& b) {
    const std::size_t h = b.size();
    calx::linalg::Matrix B(h);
    for (std::size_t i = 0; i < h; i++) B(i, 0) = b[i];
    const auto X = calx::linalg::solve(K, B);  // dense.hpp solves square systems: b is its first column
    std::vector<double> x(h);
    for (std::size_t i = 0; i < h; i++) x[i] = X(i, 0);
    return x;
  }
  po::ComplexMatrix realise(std::size_t k) const {
    const double t = non_.loss ? std::pow(10.0, -dev_.element_loss_db / 20) : 1.0;
    return po::transfer_with(meshes_[k], realisations_[k], outputs_[k], t);
  }

  po::ComplexMatrix target_;
  MeshDevice dev_;
  MeshNonidealities non_;
  bool unitary_ = true;
  std::vector<po::Mesh> meshes_;
  double gain_ = 1;
  std::vector<double> attenuation_;
  std::vector<std::vector<double>> commands_;
  std::vector<std::vector<po::ElementRealisation>> realisations_;
  std::vector<std::vector<double>> outputs_;
  po::ComplexMatrix realised_;
  std::vector<double> input_;
  std::uint64_t seed_ = 0;
  double time_ = 0;
};

}  // namespace physical_computing::photonics
