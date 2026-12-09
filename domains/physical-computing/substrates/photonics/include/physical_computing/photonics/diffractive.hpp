// Passive diffractive computing: a 4f matched-filter correlator in coherent light, the same system in incoherent
// (ambient) light with balanced differential pairs for signed kernels, a stack of phase masks and free-space
// propagation (a diffractive network), and the chromatic wrap of one relief mask (substrates/photonics/README.md,
// simulator 5; the monograph's ch. 32, Theorems ch32_ang_spec_unitarity, ch32_d2nn_universality and
// ch32_incoherent_broadband, and suite EC5's plume classifier).
//
// The task (EC5's, transcribed): three plume templates on an n × n grid over [−1, 1]² (a round background
// exp(−r²/0.5), an elongated methane plume, a compact bright fire), a scene being one template plus white Gaussian
// noise of standard deviation σ (EC5: n = 16, σ = 0.18, 60 scenes a class). EC5 scores a scene x by
// |⟨T_k, x⟩/‖T_k‖|² − ½‖T_k‖² and takes the largest: a digital correlation, no optics simulated. Here the
// correlations are formed by light, and the scores are set beside the matched filter ⟨T_k, x⟩ − ½‖T_k‖² on the same
// pixels, which is the Bayes rule for equal priors and white Gaussian noise; between two classes its error is
// Φ(−‖T_i − T_j‖/(2σ)) exactly (pairwise_error()).
//
// The coherent correlator (Vander Lugt 1964; Goodman 2005, Introduction to Fourier Optics, §8.4): the scene written
// onto a coherent field u (which needs a modulator and a laser: ambient light is not coherent), a lens to the Fourier
// plane, a passive pupil P_k = conj(Û_{T_k})/max|Û_{T_k}| (|P_k| ≤ 1), a second lens, and a detector on the
// image's centre, where the field is −α_k ⟨T_k, u⟩ with α_k = 1/max|Û_{T_k}| (Û the centred discrete transform),
// by physis::optics::four_f. The detector reads |α_k ⟨T_k, u⟩|² photons times a declared scale, with Poisson noise.
// The sign of the correlation is lost to the intensity, as in EC5's score.
//
// Incoherent light (the monograph's Theorem ch32_incoherent_broadband, part 1): intensities from distinct points of
// the scene add, so a detector reads ⟨K, S⟩ with K(r₀) = |h(r_det, r₀)|² ≥ 0 the power fraction reaching it from r₀
// (incoherent_kernel(), by propagating each point source). pupil_for_kernel() finds the passive pupil whose centre
// pixel has kernel c·W for a given W ≥ 0 with a real, non-negative amplitude response √(cW), c the largest the bound
// |P| ≤ 1 then allows. The 4f system images x to −x, so the centre's response to a source at offset x is
// −n⁻² DFT_c(P)(x), and the pupil is −n² times the inverse centred transform of the wanted response. In a
// shift-invariant system the centre pixel's kernel sums to the pupil's power transmission over all source points,
// Σ_{r₀} K(r₀) = mean|P|² ≤ 1: the other n² − 1 output pixels hold the correlation at the other shifts, unread. So no
// shift-invariant passive system gives a kernel c·W with c above 1/ΣW (shift_invariant_bound(); a pupil whose
// response carries designed phases could approach it, which pupil_for_kernel() does not attempt). A signed kernel
// W = W⁺ − W⁻ needs two detectors (part 2), whose difference has mean c⟨W, S⟩ and Poisson variance c⟨|W|, S⟩.
//
// The diffractive network (Theorem ch32_d2nn_universality): L phase masks D_ℓ = diag(e^{iφ^(ℓ)}) each followed by a
// propagation P (built here from physis::optics::angular_spectrum, unitary when no component is evanescent) and M
// detector pixels selected by S: W(φ) = S P D_L ⋯ P D_1 E, E placing the input on N_in of the N pixels (the rest
// dark). The real Jacobian of φ ↦ W and its rank (jacobian_rank()), the adjoint gradient of a loss linear in the
// intensities (gradient(), the field propagated back by P†), and the quadratic form of a differential pair.
//
// The relief mask (part 3): phase φ = 2π(n − 1)d/λ at height d; wrap_depth() is the height at which the chromatic
// wrap number reaches one, torus_coverage() the fraction of cells of the torus of two channels' phases visited as d
// runs over [0, d_max].
//
// Energy and materials: describe() of each correlator; the pre-ADC energy account is conversion_wall.hpp's.
//
// Limits: scalar, monochromatic fields (a broadband scene is a sum over wavelengths, left out); thin, ideal lenses and
// masks; periodic windows; detectors of unit pixel; no stray light, no aberration; the plume templates are EC5's,
// synthetic.
//
// Checks: tests/check_diffractive.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <functional>
#include <numbers>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigen.hpp>
#include <calx/random/stream.hpp>

#include <physis/optics/propagation.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::photonics {

namespace diffractive_detail {
namespace po = physis::optics;
using Complex = std::complex<double>;
}  // namespace diffractive_detail

using Image = std::vector<double>;  // n × n, row-major, rows of constant y

// --- The task ---

// EC5's three templates on an n × n grid over linspace(−1, 1, n).
inline std::vector<Image> plume_templates(std::size_t n) {
  if (n < 2) throw std::invalid_argument("physical_computing::photonics::plume_templates: n ≥ 2");
  std::vector<Image> t(3, Image(n * n));
  for (std::size_t j = 0; j < n; j++)
    for (std::size_t i = 0; i < n; i++) {
      const double x = -1 + 2.0 * static_cast<double>(i) / static_cast<double>(n - 1);
      const double y = -1 + 2.0 * static_cast<double>(j) / static_cast<double>(n - 1);
      t[0][j * n + i] = std::exp(-(x * x + y * y) / 0.5);
      t[1][j * n + i] = std::exp(-((x - 0.25) * (x - 0.25) / 0.08 + (y + 0.15) * (y + 0.15) / 0.35));
      t[2][j * n + i] = 1.8 * std::exp(-((x + 0.2) * (x + 0.2) + (y - 0.2) * (y - 0.2)) / 0.06);
    }
  return t;
}
// One scene of class k: the template plus white Gaussian noise of standard deviation sigma.
inline Image plume_scene(const std::vector<Image>& t, std::size_t k, double sigma, calx::random::Stream& z) {
  Image x = t.at(k);
  for (auto& v : x) v += sigma * z.normal();
  return x;
}
inline double inner(const Image& a, const Image& b) {
  double s = 0;
  for (std::size_t i = 0; i < a.size(); i++) s += a[i] * b[i];
  return s;
}
// argmax_k of scores.
inline std::size_t argmax(const std::vector<double>& s) { return static_cast<std::size_t>(std::max_element(s.begin(), s.end()) - s.begin()); }
// The matched filter, ⟨T_k, x⟩ − ½‖T_k‖².
inline std::size_t classify_matched(const std::vector<Image>& t, const Image& x) {
  std::vector<double> s(t.size());
  for (std::size_t k = 0; k < t.size(); k++) s[k] = inner(t[k], x) - 0.5 * inner(t[k], t[k]);
  return argmax(s);
}
// EC5's score from the squared correlations q_k = |⟨T_k, x⟩|²: q_k/‖T_k‖² − ½‖T_k‖².
inline std::size_t classify_ec5(const std::vector<Image>& t, const std::vector<double>& q) {
  std::vector<double> s(t.size());
  for (std::size_t k = 0; k < t.size(); k++) s[k] = q[k] / inner(t[k], t[k]) - 0.5 * inner(t[k], t[k]);
  return argmax(s);
}
// The matched filter's error between two classes in white Gaussian noise: Φ(−‖T_i − T_j‖/(2σ)).
inline double pairwise_error(const Image& a, const Image& b, double sigma) {
  double d2 = 0;
  for (std::size_t i = 0; i < a.size(); i++) d2 += (a[i] - b[i]) * (a[i] - b[i]);
  return 0.5 * std::erfc(std::sqrt(d2) / (2 * sigma) / std::numbers::sqrt2);
}

// --- Optics of the 4f system ---

struct CorrelatorDevice {
  double wavelength = 1.65e-6;  // m: the methane band (declared)
  double pixel = 10e-6;         // m: the pitch of the scene's pixels and of the detectors (declared)
  double focal_length = 5e-3;   // m (declared)
  double frame_rate = 100;      // Hz (EC5's)
};

namespace diffractive_detail {
inline po::Grid2 grid(std::size_t n, const CorrelatorDevice& d) { return {n, n, d.pixel, d.pixel}; }
// The centred discrete transform Û of an image, by physis's Fourier plane with its factor dx²/(iλf) divided out.
inline po::Field centred_transform(const po::Field& u, std::size_t n, const CorrelatorDevice& d) {
  po::Field g = po::fourier_plane(u, grid(n, d), d.wavelength, d.focal_length);
  const Complex s = d.pixel * d.pixel / Complex(0, d.wavelength * d.focal_length);
  for (auto& v : g) v /= s;
  return g;
}
// A pupil given on the Fourier plane's samples as a function of (u, v), for physis's four_f.
inline std::function<Complex(double, double)> lookup(const po::Field& p, std::size_t n, const CorrelatorDevice& d) {
  const po::Grid2 gf = po::fourier_plane_grid(grid(n, d), d.wavelength, d.focal_length);
  return [&p, n, gf](double u, double v) {
    const auto i = static_cast<std::size_t>(std::lround(u / gf.dx) + static_cast<long>(n / 2));
    const auto j = static_cast<std::size_t>(std::lround(v / gf.dy) + static_cast<long>(n / 2));
    return p[j * n + i];
  };
}
inline po::Field complexify(const Image& x) { return po::Field(x.begin(), x.end()); }
}  // namespace diffractive_detail

// The power fraction K(r₀) reaching the image's centre pixel from each point r₀ of the scene, through a 4f system
// with pupil p (sampled on the Fourier plane): the incoherent kernel, by one propagation per point source.
inline Image incoherent_kernel(const diffractive_detail::po::Field& pupil, std::size_t n, const CorrelatorDevice& d) {
  namespace po = physis::optics;
  const auto g = diffractive_detail::grid(n, d);
  const auto p = diffractive_detail::lookup(pupil, n, d);
  const std::size_t c = (n / 2) * n + n / 2;
  Image k(n * n);
  po::Field u(n * n);
  for (std::size_t r = 0; r < n * n; r++) {
    std::fill(u.begin(), u.end(), 0.0);
    u[r] = 1;
    k[r] = std::norm(po::four_f(u, g, d.wavelength, d.focal_length, p)[c]);
  }
  return k;
}

// The passive pupil (max|P| = 1) whose centre pixel has incoherent kernel c·W, W ≥ 0, for the real response √(cW),
// with c as large as passivity then allows: the centre's amplitude response to a source at offset x is
// −n⁻² DFT_c(P)(x), so the pupil is −n² times the inverse centred transform of √(cW).
struct KernelPupil {
  diffractive_detail::po::Field pupil;
  double efficiency = 0;  // c
};
inline KernelPupil pupil_for_kernel(const Image& w, std::size_t n, const CorrelatorDevice& d) {
  using diffractive_detail::Complex;
  if (w.size() != n * n) throw std::invalid_argument("physical_computing::photonics::pupil_for_kernel: an n × n kernel");
  diffractive_detail::po::Field t(n * n);
  for (std::size_t j = 0; j < n; j++)
    for (std::size_t i = 0; i < n; i++) {
      const double v = w[j * n + i];
      if (v < 0) throw std::invalid_argument("physical_computing::photonics::pupil_for_kernel: a non-negative kernel");
      t[j * n + i] = std::sqrt(v);
    }
  // −n² IDFT_c(t) = −conj(DFT_c(conj t)).
  for (auto& v : t) v = std::conj(v);
  auto p = diffractive_detail::centred_transform(t, n, d);
  double m = 0;
  for (auto& v : p) v = -std::conj(v), m = std::max(m, std::abs(v));
  if (!(m > 0)) throw std::invalid_argument("physical_computing::photonics::pupil_for_kernel: a kernel not identically zero");
  for (auto& v : p) v /= m;
  return {p, 1 / (m * m)};
}
// The largest c for which any shift-invariant passive system has kernel c·W at one pixel: 1/ΣW (the sum rule).
inline double shift_invariant_bound(const Image& w) {
  double s = 0;
  for (double v : w) s += v;
  return 1 / s;
}
// The mean of |P|², the pupil's power transmission for a uniform spectrum.
inline double pupil_transmission(const diffractive_detail::po::Field& p) {
  double s = 0;
  for (const auto& v : p) s += std::norm(v);
  return s / static_cast<double>(p.size());
}

// --- The coherent correlator ---

class CoherentCorrelator : public runtime::Backend {
 public:
  // photons_per_unit: expected photoelectrons for |field|² = 1 at a detector pixel over one frame (declared).
  CoherentCorrelator(std::vector<Image> templates, std::size_t n, CorrelatorDevice device = {}, double photons_per_unit = 0)
      : t_(std::move(templates)), n_(n), dev_(device), photons_(photons_per_unit) {
    if (t_.empty()) throw std::invalid_argument("physical_computing::photonics::CoherentCorrelator: templates");
    for (const auto& tk : t_) {
      if (tk.size() != n * n) throw std::invalid_argument("physical_computing::photonics::CoherentCorrelator: n × n templates");
      auto g = diffractive_detail::centred_transform(diffractive_detail::complexify(tk), n, dev_);
      double m = 0;
      for (const auto& v : g) m = std::max(m, std::abs(v));
      for (auto& v : g) v = std::conj(v) / m;
      pupils_.push_back(std::move(g));
      alpha_.push_back(1 / m);
    }
    scene_.assign(n * n, 0.0);
    reset(0);
  }

  std::size_t classes() const { return t_.size(); }
  const diffractive_detail::po::Field& pupil(std::size_t k) const { return pupils_.at(k); }
  double alpha(std::size_t k) const { return alpha_.at(k); }
  // The field at the image's centre behind pupil k, for a coherent scene x: −α_k ⟨T_k, x⟩ (to rounding).
  diffractive_detail::Complex centre_field(std::size_t k, const Image& x) const {
    namespace po = physis::optics;
    const auto out = po::four_f(diffractive_detail::complexify(x), diffractive_detail::grid(n_, dev_), dev_.wavelength, dev_.focal_length,
                                diffractive_detail::lookup(pupils_.at(k), n_, dev_));
    return out[(n_ / 2) * n_ + n_ / 2];
  }
  // The whole image behind pupil k, and its power over the input's.
  double power_transmission(std::size_t k, const Image& x) const {
    namespace po = physis::optics;
    const auto g = diffractive_detail::grid(n_, dev_);
    const auto out = po::four_f(diffractive_detail::complexify(x), g, dev_.wavelength, dev_.focal_length, diffractive_detail::lookup(pupils_.at(k), n_, dev_));
    return po::power(out, g) / po::power(diffractive_detail::complexify(x), g);
  }
  // The squared correlations recovered from the detectors, |field|²/α_k² (noise-free).
  std::vector<double> squared_correlations(const Image& x) const {
    std::vector<double> q(t_.size());
    for (std::size_t k = 0; k < t_.size(); k++) q[k] = std::norm(centre_field(k, x)) / (alpha_[k] * alpha_[k]);
    return q;
  }
  // The same from photon counts: each detector Poisson at photons_per_unit |field|², rescaled.
  std::vector<double> counted_correlations(const Image& x, calx::random::Stream& z) const {
    std::vector<double> q(t_.size());
    for (std::size_t k = 0; k < t_.size(); k++) {
      const double mu = photons_ * std::norm(centre_field(k, x));
      q[k] = static_cast<double>(z.poisson(mu)) / (photons_ * alpha_[k] * alpha_[k]);
    }
    return q;
  }
  // EC5's decision from the light, noise-free or counted.
  std::size_t classify(const Image& x) const { return classify_ec5(t_, squared_correlations(x)); }
  std::size_t classify(const Image& x, calx::random::Stream& z) const { return classify_ec5(t_, counted_correlations(x, z)); }

  // --- Backend ---
  runtime::TargetDescription describe() const override {
    runtime::TargetDescription d;
    d.family = "photonics", d.substrate = "coherent 4f matched-filter correlator";
    d.accepts = {tasks::Kind::function};
    for (std::size_t i = 0; i < n_ * n_; i++) d.inputs.push_back({"scene amplitude " + std::to_string(i), "1"});
    for (std::size_t k = 0; k < t_.size(); k++) d.outputs.push_back({"detector " + std::to_string(k) + " photoelectrons", "1"});
    d.time_scale = 1 / dev_.frame_rate;
    d.materials.materials = {{"silica", "lenses"},
                             {"silicon metal", "the modulator's backplane (liquid crystal on silicon) and the pupils' masks"},
                             {"indium", "the laser (indium phosphide) and the detectors (indium gallium arsenide)"},
                             {"phosphorus", "the laser (indium phosphide)"},
                             {"gallium", "the detectors (indium gallium arsenide)"},
                             {"arsenic", "the detectors (indium gallium arsenide)"}};
    d.materials.hazards = {"laser radiation: an eye hazard by its class (IEC 60825-1)", "arsenic compounds in the detectors"};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::neither;
    d.model = "Vander Lugt's matched filter in a 4f system (physis::optics::four_f; Goodman 2005 §8.4), one passive pupil and one detector per class";
    d.limits = {"the scene must be written onto a coherent field (a modulator and a laser)", "the correlation's sign is lost to the intensity",
                "thin ideal lenses, one wavelength, periodic window", "only the zero shift is read"};
    return d;
  }
  void reset(std::uint64_t seed) override {
    seed_ = seed, time_ = 0;
    std::fill(scene_.begin(), scene_.end(), 0.0);
  }
  void apply(std::span<const double> inputs, double duration) override {
    if (inputs.size() != n_ * n_) throw std::invalid_argument("physical_computing::photonics::CoherentCorrelator::apply: one amplitude per pixel");
    std::copy(inputs.begin(), inputs.end(), scene_.begin());
    time_ += duration;
  }
  std::vector<double> read() const override {
    std::vector<double> out(t_.size());
    for (std::size_t k = 0; k < t_.size(); k++) out[k] = photons_ * std::norm(centre_field(k, scene_));
    return out;
  }
  double time() const override { return time_; }
  runtime::Provenance provenance() const override {
    runtime::Provenance p;
    p.family = "photonics", p.substrate = "coherent 4f matched-filter correlator", p.model = describe().model, p.version = "1", p.seed = seed_;
    p.conditions = {{"wavelength (m)", dev_.wavelength}, {"pixel (m)", dev_.pixel}, {"focal length (m)", dev_.focal_length}, {"photons per unit field²", photons_}};
    return p;
  }

 private:
  std::vector<Image> t_;
  std::size_t n_;
  CorrelatorDevice dev_;
  double photons_;
  std::vector<diffractive_detail::po::Field> pupils_;
  std::vector<double> alpha_;
  Image scene_;
  std::uint64_t seed_ = 0;
  double time_ = 0;
};

// --- Incoherent light: balanced differential pairs ---

// A signed kernel's positive and negative lobes.
inline std::pair<Image, Image> lobes(const Image& w) {
  Image p(w.size()), m(w.size());
  for (std::size_t i = 0; i < w.size(); i++) p[i] = std::max(w[i], 0.0), m[i] = std::max(-w[i], 0.0);
  return {p, m};
}
// The differential feature of a pair of kernels (K⁺, K⁻) on a scene of expected photon counts S: its mean and its
// Poisson variance, and their SNR, mean²/variance.
struct DifferentialFeature {
  double mean = 0, variance = 0;
  double snr() const { return mean * mean / variance; }
};
inline DifferentialFeature differential(const Image& kp, const Image& km, const Image& s) {
  const double mp = inner(kp, s), mm = inner(km, s);
  return {mp - mm, mp + mm};
}

// The incoherent correlator: the scene's light split equally among the pairs' 2C paths, each a 4f system whose
// centre pixel has kernel c·W^± (c common to a pair, the smaller of its two lobes' passive limits). Its counts.
class IncoherentCorrelator {
 public:
  IncoherentCorrelator(std::vector<Image> signed_kernels, std::size_t n, CorrelatorDevice device = {}) : w_(std::move(signed_kernels)), n_(n), dev_(device) {
    const double split = 1.0 / static_cast<double>(2 * w_.size());
    for (const auto& w : w_) {
      const auto [p, m] = lobes(w);
      // A lobe that is identically zero needs no path and sets no limit.
      auto pupil_or_dark = [&](const Image& lobe) {
        if (*std::max_element(lobe.begin(), lobe.end()) == 0) return KernelPupil{diffractive_detail::po::Field(n * n, 0.0), 1e300};
        return pupil_for_kernel(lobe, n, dev_);
      };
      const auto pp = pupil_or_dark(p), pm = pupil_or_dark(m);
      const double c = std::min(pp.efficiency, pm.efficiency) * split;
      Image kp(p), km(m);
      for (auto& v : kp) v *= c;
      for (auto& v : km) v *= c;
      kp_.push_back(std::move(kp)), km_.push_back(std::move(km)), c_.push_back(c);
      pupils_.push_back(pp.pupil), pupils_.push_back(pm.pupil);
    }
  }
  std::size_t pairs() const { return w_.size(); }
  double efficiency(std::size_t c) const { return c_.at(c); }
  const Image& positive(std::size_t c) const { return kp_.at(c); }
  const Image& negative(std::size_t c) const { return km_.at(c); }
  const diffractive_detail::po::Field& pupil(std::size_t c, bool negative_lobe) const { return pupils_.at(2 * c + (negative_lobe ? 1 : 0)); }
  DifferentialFeature feature(std::size_t c, const Image& s) const { return differential(kp_.at(c), km_.at(c), s); }
  // One frame's differential counts, N⁺ − N⁻ for each pair, Poisson.
  std::vector<double> counts(const Image& s, calx::random::Stream& z) const {
    std::vector<double> d(w_.size());
    for (std::size_t c = 0; c < w_.size(); c++)
      d[c] = static_cast<double>(z.poisson(inner(kp_[c], s))) - static_cast<double>(z.poisson(inner(km_[c], s)));
    return d;
  }
  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "photonics", d.substrate = "incoherent 4f correlator with balanced pairs";
    d.accepts = {tasks::Kind::function};
    for (std::size_t i = 0; i < n_ * n_; i++) d.inputs.push_back({"scene photon count " + std::to_string(i), "1"});
    for (std::size_t c = 0; c < w_.size(); c++) d.outputs.push_back({"differential count " + std::to_string(c), "1"});
    d.time_scale = 1 / dev_.frame_rate;
    d.materials.materials = {{"silica", "lenses and relief masks"},
                             {"indium", "the detectors (indium gallium arsenide on indium phosphide)"},
                             {"gallium", "the detectors (indium gallium arsenide)"},
                             {"arsenic", "the detectors (indium gallium arsenide)"},
                             {"phosphorus", "the detectors' substrate (indium phosphide)"},
                             {"silicon metal", "the readout"}};
    d.materials.hazards = {"arsenic compounds in the detectors"};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::neither;
    d.model = "a shift-invariant 4f system per lobe under spatially incoherent light, intensities adding (Goodman 2005 §6.1), balanced pairs for signed kernels";
    d.limits = {"one wavelength", "the scene's light split equally among the paths", "only the zero shift of each path is read", "shot noise only"};
    return d;
  }

 private:
  std::vector<Image> w_;
  std::size_t n_;
  CorrelatorDevice dev_;
  std::vector<Image> kp_, km_;
  std::vector<double> c_;
  std::vector<diffractive_detail::po::Field> pupils_;
};

// --- The diffractive network ---
// (provisional: to move to physis optics, beside propagation.hpp, as is incoherent_kernel() above)

// The propagation matrix of n samples spaced dx over z by the angular spectrum (column j: the propagated e_j).
inline std::vector<diffractive_detail::Complex> propagation_matrix(std::size_t n, double dx, double wavelength, double z) {
  namespace po = physis::optics;
  std::vector<diffractive_detail::Complex> p(n * n);
  po::Field e(n);
  for (std::size_t j = 0; j < n; j++) {
    std::fill(e.begin(), e.end(), 0.0);
    e[j] = 1;
    const auto c = po::angular_spectrum(e, dx, wavelength, z);
    for (std::size_t i = 0; i < n; i++) p[i * n + j] = c[i];
  }
  return p;
}

class DiffractiveNetwork {
 public:
  using Complex = diffractive_detail::Complex;
  using Field = diffractive_detail::po::Field;
  // p: the n × n propagation (row-major); inputs and detectors: the pixels lit and read.
  DiffractiveNetwork(std::vector<Complex> p, std::size_t n, std::size_t layers, std::vector<std::size_t> inputs, std::vector<std::size_t> detectors)
      : p_(std::move(p)), n_(n), layers_(layers), in_(std::move(inputs)), det_(std::move(detectors)) {
    if (p_.size() != n * n || layers == 0) throw std::invalid_argument("physical_computing::photonics::DiffractiveNetwork: an n × n propagation and a layer");
  }
  std::size_t pixels() const { return n_; }
  std::size_t layers() const { return layers_; }
  std::size_t parameters() const { return n_ * layers_; }

  // The field after layer ℓ's mask and propagation, from an input on the lit pixels; phases[ℓ n + j].
  Field forward(const Field& input, const std::vector<double>& phases, std::size_t upto) const {
    Field u(n_, 0.0);
    for (std::size_t a = 0; a < in_.size(); a++) u[in_[a]] = input[a];
    for (std::size_t l = 0; l < upto; l++) {
      for (std::size_t j = 0; j < n_; j++) u[j] *= std::polar(1.0, phases[l * n_ + j]);
      u = mul(u);
    }
    return u;
  }
  // The detectors' fields and intensities.
  Field detected(const Field& input, const std::vector<double>& phases) const {
    const auto u = forward(input, phases, layers_);
    Field y(det_.size());
    for (std::size_t m = 0; m < det_.size(); m++) y[m] = u[det_[m]];
    return y;
  }
  std::vector<double> intensities(const Field& input, const std::vector<double>& phases) const {
    const auto y = detected(input, phases);
    std::vector<double> i(y.size());
    for (std::size_t m = 0; m < y.size(); m++) i[m] = std::norm(y[m]);
    return i;
  }
  // The compression matrix W (M × N_in, row-major).
  Field matrix(const std::vector<double>& phases) const {
    Field w(det_.size() * in_.size());
    Field e(in_.size());
    for (std::size_t a = 0; a < in_.size(); a++) {
      std::fill(e.begin(), e.end(), 0.0);
      e[a] = 1;
      const auto y = detected(e, phases);
      for (std::size_t m = 0; m < det_.size(); m++) w[m * in_.size() + a] = y[m];
    }
    return w;
  }
  // ∂L/∂φ for L = Σ_m weights_m I_m, by the adjoint: g = A_ℓ† S† (w ⊙ y), ∂L/∂φ_j^(ℓ) = −2 Im(conj(g_j) v_j), v the
  // field just after mask ℓ and A_ℓ the system from there to the detectors.
  std::vector<double> gradient(const Field& input, const std::vector<double>& phases, const std::vector<double>& weights) const {
    std::vector<Field> after(layers_);  // the field just after each mask
    Field u(n_, 0.0);
    for (std::size_t a = 0; a < in_.size(); a++) u[in_[a]] = input[a];
    for (std::size_t l = 0; l < layers_; l++) {
      for (std::size_t j = 0; j < n_; j++) u[j] *= std::polar(1.0, phases[l * n_ + j]);
      after[l] = u;
      u = mul(u);
    }
    Field g(n_, 0.0);
    for (std::size_t m = 0; m < det_.size(); m++) g[det_[m]] += weights[m] * u[det_[m]];
    std::vector<double> grad(n_ * layers_);
    for (std::size_t l = layers_; l-- > 0;) {
      g = mul_adjoint(g);  // back through P
      for (std::size_t j = 0; j < n_; j++) grad[l * n_ + j] = -2 * std::imag(std::conj(g[j]) * after[l][j]);
      for (std::size_t j = 0; j < n_; j++) g[j] *= std::polar(1.0, -phases[l * n_ + j]);  // back through D_ℓ
    }
    return grad;
  }
  // The rank of the real Jacobian of φ ↦ W (2 M N_in rows, L N columns), from the eigenvalues of JᵀJ above
  // tolerance × the largest.
  std::size_t jacobian_rank(const std::vector<double>& phases, double tolerance = 1e-9) const {
    const std::size_t rows = 2 * det_.size() * in_.size(), cols = parameters();
    std::vector<double> J(rows * cols);
    for (std::size_t a = 0; a < in_.size(); a++) {
      std::vector<Field> after(layers_);
      Field u(n_, 0.0);
      u[in_[a]] = 1;
      for (std::size_t l = 0; l < layers_; l++) {
        for (std::size_t j = 0; j < n_; j++) u[j] *= std::polar(1.0, phases[l * n_ + j]);
        after[l] = u;
        u = mul(u);
      }
      // For each detector m, back-propagate e_m to get row m of A_ℓ (as conj of the adjoint field).
      for (std::size_t m = 0; m < det_.size(); m++) {
        Field g(n_, 0.0);
        g[det_[m]] = 1;
        for (std::size_t l = layers_; l-- > 0;) {
          g = mul_adjoint(g);
          for (std::size_t j = 0; j < n_; j++) {
            const Complex dw = Complex(0, 1) * std::conj(g[j]) * after[l][j];  // ∂W_{m a}/∂φ_j^(ℓ)
            const std::size_t row = 2 * (m * in_.size() + a), col = l * n_ + j;
            J[row * cols + col] = dw.real(), J[(row + 1) * cols + col] = dw.imag();
          }
          for (std::size_t j = 0; j < n_; j++) g[j] *= std::polar(1.0, -phases[l * n_ + j]);
        }
      }
    }
    calx::linalg::Matrix G(cols);
    for (std::size_t i = 0; i < cols; i++)
      for (std::size_t j = 0; j <= i; j++) {
        double s = 0;
        for (std::size_t r = 0; r < rows; r++) s += J[r * cols + i] * J[r * cols + j];
        G(i, j) = G(j, i) = s;
      }
    const auto ev = calx::linalg::symmetric_eigen(G).values;
    const double top = ev.empty() ? 0 : ev.back();
    std::size_t rank = 0;
    for (double v : ev)
      if (v > tolerance * top) rank++;
    return rank;
  }

 private:
  Field mul(const Field& u) const {
    Field v(n_, 0.0);
    for (std::size_t i = 0; i < n_; i++)
      for (std::size_t j = 0; j < n_; j++) v[i] += p_[i * n_ + j] * u[j];
    return v;
  }
  Field mul_adjoint(const Field& u) const {
    Field v(n_, 0.0);
    for (std::size_t i = 0; i < n_; i++)
      for (std::size_t j = 0; j < n_; j++) v[j] += std::conj(p_[i * n_ + j]) * u[i];
    return v;
  }
  std::vector<Complex> p_;
  std::size_t n_, layers_;
  std::vector<std::size_t> in_, det_;
};

// --- The relief mask ---

inline double relief_phase(double height, double wavelength, double index) { return 2 * std::numbers::pi * (index - 1) * height / wavelength; }
// The height at which the chromatic wrap number d |(n₁ − 1)/λ₁ − (n₂ − 1)/λ₂| reaches one.
inline double wrap_depth(double n1, double lambda1, double n2, double lambda2) { return 1 / std::fabs((n1 - 1) / lambda1 - (n2 - 1) / lambda2); }
// The fraction of a cells × cells grid on the torus [0, 2π)² that the pair of wrapped phases visits as the height
// runs over [0, d_max] (sampled finely enough that no step skips a cell).
inline double torus_coverage(double d_max, double n1, double lambda1, double n2, double lambda2, std::size_t cells) {
  const double a = 2 * std::numbers::pi * (n1 - 1) / lambda1, b = 2 * std::numbers::pi * (n2 - 1) / lambda2;
  const double cell = 2 * std::numbers::pi / static_cast<double>(cells);
  const auto steps = static_cast<std::size_t>(std::ceil(d_max * std::max(a, b) / (0.1 * cell))) + 1;
  std::vector<char> seen(cells * cells, 0);
  for (std::size_t s = 0; s <= steps; s++) {
    const double d = d_max * static_cast<double>(s) / static_cast<double>(steps);
    const auto i = static_cast<std::size_t>(std::fmod(a * d, 2 * std::numbers::pi) / cell) % cells;
    const auto j = static_cast<std::size_t>(std::fmod(b * d, 2 * std::numbers::pi) / cell) % cells;
    seen[j * cells + i] = 1;
  }
  std::size_t c = 0;
  for (char v : seen) c += static_cast<std::size_t>(v);
  return static_cast<double>(c) / static_cast<double>(cells * cells);
}

}  // namespace physical_computing::photonics
