// Checks of passive diffractive computing (diffractive.hpp): the coherent 4f correlator against the digital
// correlation on EC5's plume task, the matched filter's exact pairwise error, the incoherent kernel and its sum rule,
// the random-phase average, balanced pairs under shot noise, classification in incoherent light beside a camera,
// the diffractive network's Jacobian rank and adjoint gradient (Theorem ch32_d2nn_universality), and the relief
// mask's chromatic wrap (Theorem ch32_incoherent_broadband, part 3).
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <numbers>
#include <numeric>
#include <vector>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <physical_computing/photonics/diffractive.hpp>

namespace ph = physical_computing::photonics;
using Complex = std::complex<double>;
using ph::Image;

namespace {

constexpr std::size_t n = 16;

double norm_sq(const Image& a) { return ph::inner(a, a); }

// Decide among three classes from pairwise margins (i over j when margin[i][j] > 0): the class beating both others,
// or on a cycle the largest summed margin.
std::size_t tournament(const double margin[3][3]) {
  for (std::size_t i = 0; i < 3; i++) {
    int wins = 0;
    for (std::size_t j = 0; j < 3; j++)
      if (j != i && margin[i][j] > 0) wins++;
    if (wins == 2) return i;
  }
  std::vector<double> s(3, 0);
  for (std::size_t i = 0; i < 3; i++)
    for (std::size_t j = 0; j < 3; j++)
      if (j != i) s[i] += margin[i][j];
  return ph::argmax(s);
}

}  // namespace

int main() {
  calx::verification::Suite s;
  const auto T = ph::plume_templates(n);
  const ph::CorrelatorDevice dev;

  // --- The coherent correlator against the digital correlation ---
  {
    ph::CoherentCorrelator cc(T, n, dev);
    calx::random::Stream z(17, 0xd1ff, 1, 0);
    double worst = 0;
    bool passive = true;
    for (int r = 0; r < 30; r++) {
      const auto x = ph::plume_scene(T, static_cast<std::size_t>(r % 3), 0.18, z);
      for (std::size_t k = 0; k < 3; k++) {
        const Complex want = -cc.alpha(k) * ph::inner(T[k], x);
        worst = std::max(worst, std::abs(cc.centre_field(k, x) - want) / std::abs(want));
        if (cc.power_transmission(k, x) > 1 + 1e-12) passive = false;
      }
    }
    for (std::size_t k = 0; k < 3; k++)
      for (const auto& v : cc.pupil(k))
        if (std::abs(v) > 1 + 1e-12) passive = false;
    std::printf("coherent 4f: centre field = −α⟨T,x⟩ to %.3e (30 scenes × 3 pupils)\n", worst);
    s.check("the 4f correlator's centre field equals −α_k⟨T_k, x⟩", worst, 1e-12);
    s.require("pupils are passive (|P| ≤ 1) and no image carries more power than its scene", passive);
  }

  // --- The matched filter's pairwise error, exactly ---
  {
    double d01 = 0;
    for (std::size_t i = 0; i < n * n; i++) d01 += (T[0][i] - T[1][i]) * (T[0][i] - T[1][i]);
    d01 = std::sqrt(d01);
    const double sigma = d01 / (2 * 1.2);  // pairwise error Φ(−1.2) ≈ 0.115
    const double want = ph::pairwise_error(T[0], T[1], sigma);
    calx::random::Stream z(23, 0xd1ff, 2, 0);
    const int trials = 20000;
    int wrong = 0;
    const double cut = 0.5 * (norm_sq(T[0]) - norm_sq(T[1]));
    for (int r = 0; r < trials; r++) {
      const auto x = ph::plume_scene(T, 0, sigma, z);
      if (ph::inner(T[0], x) - ph::inner(T[1], x) < cut) wrong++;
    }
    const double got = static_cast<double>(wrong) / trials, se = std::sqrt(want * (1 - want) / trials);
    std::printf("pairwise error at σ = %.3f: %.4f against Φ(−d/2σ) = %.4f (z = %.2f)\n", sigma, got, want, (got - want) / se);
    s.check("the matched filter's pairwise error is Φ(−‖T_i − T_j‖/(2σ)) (|z|)", std::fabs(got - want) / se, 4.0);
  }

  // --- EC5's task: light against pixels ---
  {
    double dmin = 1e300;
    for (std::size_t i = 0; i < 3; i++)
      for (std::size_t j = i + 1; j < 3; j++) {
        double d = 0;
        for (std::size_t q = 0; q < n * n; q++) d += (T[i][q] - T[j][q]) * (T[i][q] - T[j][q]);
        dmin = std::min(dmin, std::sqrt(d));
      }
    std::printf("EC5 task: the closest templates are %.3f apart, %.1f σ at σ = 0.18; pairwise error ≤ %.2e\n", dmin, dmin / 0.18,
                0.5 * std::erfc(dmin / (2 * 0.18) / std::numbers::sqrt2));
    ph::CoherentCorrelator cc(T, n, dev);
    for (double sigma : {0.18, 1.0}) {
      const int per = sigma < 0.5 ? 60 : 500;
      calx::random::Stream z(7711, 0xd1ff, 3, static_cast<std::uint32_t>(sigma * 100));
      int ok_light = 0, ok_ec5 = 0, ok_mf = 0, same = 0;
      for (int r = 0; r < 3 * per; r++) {
        const auto k = static_cast<std::size_t>(r % 3);
        const auto x = ph::plume_scene(T, k, sigma, z);
        std::vector<double> q(3);
        for (std::size_t c = 0; c < 3; c++) q[c] = ph::inner(T[c], x) * ph::inner(T[c], x);
        const auto light = cc.classify(x), ec5 = ph::classify_ec5(T, q), mf = ph::classify_matched(T, x);
        ok_light += light == k, ok_ec5 += ec5 == k, ok_mf += mf == k, same += light == ec5;
      }
      const double total = 3.0 * per;
      std::printf("σ = %.2f, %d scenes: light (EC5's score) %.4f, pixels with EC5's score %.4f, matched filter %.4f; same decisions %d/%d\n", sigma,
                  3 * per, ok_light / total, ok_ec5 / total, ok_mf / total, same, 3 * per);
      if (sigma < 0.5) {
        s.require("EC5's task at σ = 0.18: light and pixels both classify every scene", ok_light == 3 * per && ok_mf == 3 * per);
      } else {
        s.require("at σ = 1 the light makes EC5's digital decisions on every scene, and the matched filter does at least as well", same == 3 * per && ok_mf >= ok_ec5);
      }
    }
    // Shot noise at the three detectors.
    std::printf("EC5's task with photon counting at the detectors (σ = 0.18, 300 scenes):\n");
    double acc_low = 1, acc_high = 0;
    for (double photons : {3.0, 30.0, 1000.0, 30000.0}) {
      ph::CoherentCorrelator counted(T, n, dev, photons);
      calx::random::Stream z(31, 0xd1ff, 4, static_cast<std::uint32_t>(photons));
      int ok = 0;
      double mean_count = 0;
      for (int r = 0; r < 300; r++) {
        const auto k = static_cast<std::size_t>(r % 3);
        const auto x = ph::plume_scene(T, k, 0.18, z);
        ok += counted.classify(x, z) == k;
        mean_count += photons * std::norm(counted.centre_field(k, x)) / 300;
      }
      std::printf("  %7.0f photons per unit field²: own detector's mean count %9.2f, accuracy %.4f\n", photons, mean_count, ok / 300.0);
      if (photons == 3.0) acc_low = ok / 300.0;
      if (photons == 30000.0) acc_high = ok / 300.0;
    }
    s.require("shot noise at the detectors lowers the accuracy at few photons and not at many", acc_low < 0.95 && acc_high == 1.0);
  }

  // --- Incoherent light ---
  {
    const auto kp = ph::pupil_for_kernel(T[0], n, dev);
    const auto K = ph::incoherent_kernel(kp.pupil, n, dev);
    double worst = 0, ksum = 0, kmin = 1e300;
    const double wmax = *std::max_element(T[0].begin(), T[0].end());
    for (std::size_t i = 0; i < n * n; i++) {
      worst = std::max(worst, std::fabs(K[i] - kp.efficiency * T[0][i]) / (kp.efficiency * wmax));
      ksum += K[i], kmin = std::min(kmin, K[i]);
    }
    const double tr = ph::pupil_transmission(kp.pupil);
    std::printf("incoherent kernel of the pupil for K ∝ T₀: |K − cT₀|/(c max T₀) = %.2e, c = %.4e, min K = %.2e, Σ K = %.6e, mean|P|² = %.6e\n", worst,
                kp.efficiency, kmin, ksum, tr);
    std::printf("  so the centre pixel collects on average %.2e of each source pixel's light (1/n² = %.2e); c ΣT₀ = %.4f of the ideal\n", ksum / (n * n),
                1.0 / (n * n), kp.efficiency * std::accumulate(T[0].begin(), T[0].end(), 0.0));
    s.check("the point-source kernel through four_f is c·W for the constructed pupil", worst, 1e-10);
    s.check("the sum rule Σ_r₀ K(r₀) = mean|P|² ≤ 1 (shift invariance)", std::fabs(ksum - tr) / tr, 1e-12);

    // The random-phase average: incoherent light as an ensemble of coherent fields with independent phases.
    Image S(n * n);
    for (std::size_t i = 0; i < n * n; i++) S[i] = T[1][i] + 0.2;
    const double exact = ph::inner(K, S);
    calx::random::Stream z(41, 0xd1ff, 5, 0);
    const int R = 1000;
    double m = 0, m2 = 0;
    physis::optics::Field u(n * n);
    const auto g = physis::optics::Grid2{n, n, dev.pixel, dev.pixel};
    const auto& pupil = kp.pupil;
    const physis::optics::Grid2 gf = physis::optics::fourier_plane_grid(g, dev.wavelength, dev.focal_length);
    auto P = [&pupil, gf](double a, double b) {
      const auto i = static_cast<std::size_t>(std::lround(a / gf.dx) + static_cast<long>(n / 2));
      const auto j = static_cast<std::size_t>(std::lround(b / gf.dy) + static_cast<long>(n / 2));
      return pupil[j * n + i];
    };
    for (int r = 0; r < R; r++) {
      for (std::size_t i = 0; i < n * n; i++) u[i] = std::polar(std::sqrt(S[i]), 2 * std::numbers::pi * z.uniform());
      const double I = std::norm(physis::optics::four_f(u, g, dev.wavelength, dev.focal_length, P)[(n / 2) * n + n / 2]);
      m += I, m2 += I * I;
    }
    m /= R;
    const double se = std::sqrt((m2 / R - m * m) / R);
    std::printf("random-phase average over %d realisations: %.6e against ⟨K, S⟩ = %.6e (z = %.2f)\n", R, m, exact, (m - exact) / se);
    s.check("intensities from incoherent points add: the random-phase mean is ⟨K, S⟩ (|z|)", std::fabs(m - exact) / se, 4.0);
  }

  // --- Balanced pairs under shot noise ---
  const double b = 1;
  auto llr = [&](std::size_t i, std::size_t j) {
    Image w(n * n);
    for (std::size_t q = 0; q < n * n; q++) w[q] = std::log((b + T[i][q]) / (b + T[j][q]));
    return w;
  };
  {
    const auto W = llr(0, 1);
    const auto [wp, wm] = ph::lobes(W);
    const double n0 = 2000;
    Image S(n * n);
    for (std::size_t q = 0; q < n * n; q++) S[q] = n0 * (b + T[0][q]);
    const auto f = ph::differential(wp, wm, S);
    calx::random::Stream z(43, 0xd1ff, 6, 0);
    const int R = 20000;
    double m = 0, m2 = 0;
    const double mp = ph::inner(wp, S), mm = ph::inner(wm, S);
    for (int r = 0; r < R; r++) {
      const double d = static_cast<double>(z.poisson(mp)) - static_cast<double>(z.poisson(mm));
      m += d, m2 += d * d;
    }
    m /= R;
    const double v = m2 / R - m * m;
    const double zm = (m - f.mean) / std::sqrt(f.variance / R), zv = (v - f.variance) / (f.variance * std::sqrt(2.0 / R));
    std::printf("balanced pair, Poisson counts: mean %.2f against %.2f (z = %.2f), variance %.1f against ⟨|W|, S⟩ = %.1f (z = %.2f); SNR %.2f\n", m, f.mean,
                zm, v, f.variance, zv, f.snr());
    s.check("the differential count's mean and variance are ⟨W, S⟩ and ⟨|W|, S⟩ (max |z|)", std::max(std::fabs(zm), std::fabs(zv)), 4.0);

    // A uniform drift of the illumination, δ per pixel.
    Image drift(n * n, 100.0);
    Image wz = W;
    const double mean_w = std::accumulate(W.begin(), W.end(), 0.0) / (n * n);
    for (auto& x : wz) x -= mean_w;
    const auto [zp, zmn] = ph::lobes(wz);
    const double shift = ph::differential(wp, wm, drift).mean, shift_zero = ph::differential(zp, zmn, drift).mean;
    std::printf("a uniform drift of 100 photons a pixel shifts the pair for log-ratio W by %.2f (δ⟨W,1⟩ = %.2f) and for W − mean(W) by %.2e\n", shift,
                100 * std::accumulate(W.begin(), W.end(), 0.0), shift_zero);
    s.require("a balanced pair cancels a uniform drift only when ⟨W, 1⟩ = 0", std::fabs(shift) > 1 && std::fabs(shift_zero) < 1e-9);

    // One pair for T₀ − T₁ against two separate channels T₀ and T₁ subtracted afterwards.
    Image d(n * n), sum(n * n);
    for (std::size_t q = 0; q < n * n; q++) d[q] = T[0][q] - T[1][q], sum[q] = T[0][q] + T[1][q];
    const auto [dp, dm] = ph::lobes(d);
    std::printf("variance of ⟨T₀ − T₁, S⟩: one balanced pair %.1f, two channels subtracted %.1f (ratio %.3f)\n", ph::differential(dp, dm, S).variance,
                ph::inner(sum, S), ph::differential(dp, dm, S).variance / ph::inner(sum, S));

    // The methane photon bound μ ≥ 2 SNR/Δτ², against the exact Poisson SNR μ(1 − e^{−Δτ})²/(1 + e^{−Δτ}).
    for (double dt : {0.01, 0.05, 0.2}) {
      const double approx = 2 * 10 / (dt * dt), exact = 10 * (1 + std::exp(-dt)) / ((1 - std::exp(-dt)) * (1 - std::exp(-dt)));
      std::printf("  methane, SNR 10, Δτ = %.2f: μ ≥ %.4e by the monograph's bound, %.4e exactly (ratio %.4f)\n", dt, approx, exact, exact / approx);
    }
  }

  // --- Classification in incoherent light: a camera, the best passive optics, and 4f correlators ---
  {
    const std::size_t pi_[3] = {0, 0, 1}, pj_[3] = {1, 2, 2};
    std::vector<Image> W;
    for (int c = 0; c < 3; c++) W.push_back(llr(pi_[c], pj_[c]));
    ph::IncoherentCorrelator ic(W, n, dev);
    // The best passive collection: Σ over the six kernels at each source pixel at most one.
    double colmax = 0;
    for (std::size_t q = 0; q < n * n; q++) {
      double t = 0;
      for (int c = 0; c < 3; c++) t += std::fabs(W[c][q]);
      colmax = std::max(colmax, t);
    }
    const double cstar = 1 / colmax;
    // The shift-invariant bound on each pair's c (the sum rule), with the same six-way split.
    std::vector<double> cbound(3);
    for (int c = 0; c < 3; c++) {
      const auto [wp, wm] = ph::lobes(W[c]);
      cbound[c] = std::min(ph::shift_invariant_bound(wp), ph::shift_invariant_bound(wm)) / 6;
    }
    std::printf("incoherent classification (b = 1, pairwise log-likelihood ratios): c of the 4f pupils %.3e %.3e %.3e, shift-invariant bound %.3e %.3e "
                "%.3e, best passive %.3e\n",
                ic.efficiency(0), ic.efficiency(1), ic.efficiency(2), cbound[0], cbound[1], cbound[2], cstar);
    std::printf("  photons/pixel   camera   best passive   shift-invariant bound   4f pupils\n");
    bool order = true;
    double cam10 = 0;
    for (double n0 : {1.0, 10.0, 100.0, 1000.0, 10000.0, 100000.0}) {
      calx::random::Stream z(53, 0xd1ff, 7, static_cast<std::uint32_t>(n0));
      int ok_cam = 0, ok_best = 0, ok_bound = 0, ok_4f = 0;
      const int per = 300;
      for (int r = 0; r < 3 * per; r++) {
        const auto k = static_cast<std::size_t>(r % 3);
        Image S(n * n);
        for (std::size_t q = 0; q < n * n; q++) S[q] = n0 * (b + T[k][q]);
        // The camera: Poisson counts in every pixel, the exact log-likelihood.
        std::vector<double> ll(3, 0);
        for (std::size_t q = 0; q < n * n; q++) {
          const double N = static_cast<double>(z.poisson(S[q]));
          for (std::size_t c = 0; c < 3; c++) ll[c] += N * std::log(n0 * (b + T[c][q])) - n0 * (b + T[c][q]);
        }
        ok_cam += ph::argmax(ll) == k;
        // Optics: each pair's differential count against its threshold c θ_ij, θ_ij = n0 Σ(T_i − T_j).
        double m4[3][3] = {}, mb[3][3] = {}, ms[3][3] = {};
        const auto d4 = ic.counts(S, z);
        for (int c = 0; c < 3; c++) {
          double theta = 0;
          for (std::size_t q = 0; q < n * n; q++) theta += n0 * (T[pi_[c]][q] - T[pj_[c]][q]);
          const auto [wp, wm] = ph::lobes(W[c]);
          const double db = static_cast<double>(z.poisson(cstar * ph::inner(wp, S))) - static_cast<double>(z.poisson(cstar * ph::inner(wm, S)));
          const double ds = static_cast<double>(z.poisson(cbound[c] * ph::inner(wp, S))) - static_cast<double>(z.poisson(cbound[c] * ph::inner(wm, S)));
          ms[pi_[c]][pj_[c]] = ds - cbound[c] * theta, ms[pj_[c]][pi_[c]] = -ms[pi_[c]][pj_[c]];
          m4[pi_[c]][pj_[c]] = d4[c] - ic.efficiency(c) * theta, m4[pj_[c]][pi_[c]] = -m4[pi_[c]][pj_[c]];
          mb[pi_[c]][pj_[c]] = db - cstar * theta, mb[pj_[c]][pi_[c]] = -mb[pi_[c]][pj_[c]];
        }
        ok_4f += tournament(m4) == k, ok_best += tournament(mb) == k, ok_bound += tournament(ms) == k;
      }
      const double tot = 3.0 * per;
      std::printf("  %10.0f   %7.4f   %11.4f   %21.4f   %9.4f\n", n0, ok_cam / tot, ok_best / tot, ok_bound / tot, ok_4f / tot);
      if (ok_cam + 3 * 15 < ok_best || ok_best + 3 * 15 < ok_bound || ok_bound + 3 * 15 < ok_4f) order = false;
      if (n0 == 10.0) cam10 = ok_cam / tot;
    }
    s.require("in shot noise: camera ≥ best passive optics ≥ the shift-invariant bound ≥ the 4f pupils (within sampling)", order && cam10 > 0.9);
  }

  // --- The diffractive network ---
  {
    const double dx = 2e-6, lambda = 1.65e-6, z = 50e-6;
    std::vector<double> rank_full, rank_pad;
    calx::random::Stream rz(61, 0xd1ff, 8, 0);
    auto phases = [&](std::size_t count) {
      std::vector<double> p(count);
      for (auto& v : p) v = 2 * std::numbers::pi * rz.uniform();
      return p;
    };
    // Unitarity of the propagation (no component evanescent: λ/(2dx) < 1).
    const std::size_t N = 16;
    const auto P = ph::propagation_matrix(N, dx, lambda, z);
    double defect = 0;
    for (std::size_t i = 0; i < N; i++)
      for (std::size_t j = 0; j < N; j++) {
        Complex g = 0;
        for (std::size_t k = 0; k < N; k++) g += std::conj(P[k * N + i]) * P[k * N + j];
        defect = std::max(defect, std::abs(g - (i == j ? 1.0 : 0.0)));
      }
    s.check("the angular-spectrum propagation matrix is unitary", defect, 1e-12);
    std::vector<std::size_t> all(N), half(8), two = {5, 11};
    for (std::size_t i = 0; i < N; i++) all[i] = i;
    for (std::size_t i = 0; i < 8; i++) half[i] = 4 + i;
    std::printf("diffractive network, N = 16 pixels, M = 2 detectors: Jacobian rank by depth L\n  L   all 16 lit (2MN = 64, 2MN − M² = 60)   8 lit, 8 dark (2MN_in = 32)\n");
    std::size_t r_full5 = 0, r_full3 = 0, r_pad2 = 0, r_pad3 = 0;
    for (std::size_t L = 1; L <= 5; L++) {
      ph::DiffractiveNetwork full(P, N, L, all, two), pad(P, N, L, half, two);
      const auto ph1 = phases(N * L);
      const auto rf = full.jacobian_rank(ph1), rp = pad.jacobian_rank(ph1);
      std::printf("  %zu   %zu   %zu\n", L, rf, rp);
      if (L == 5) r_full5 = rf;
      if (L == 3) r_full3 = rf;
      if (L == 2) r_pad2 = rp;
      if (L == 3) r_pad3 = rp;
    }
    // A uniform phase on any mask is a global phase of W, so L masks give at most N_in + (L − 1)(N − 1) directions.
    s.require("rank = min(N_in + (L − 1)(N − 1), dim): every pixel lit stops at 2MN − M² = 60 (rows orthonormal), not 2MN = 64; with dark pixels 2MN_in = 32",
              r_full5 == 60 && r_full3 == 46 && r_pad2 == 23 && r_pad3 == 32);
    // The unitary case, N = 6: U(6) has dimension 36.
    const std::size_t Nu = 6;
    const auto Pu = ph::propagation_matrix(Nu, dx, lambda, z);
    std::vector<std::size_t> allu(Nu);
    for (std::size_t i = 0; i < Nu; i++) allu[i] = i;
    std::size_t first = 0;
    std::printf("  N = 6, every pixel lit and read (dim U(6) = 36): rank by L =");
    for (std::size_t L = 1; L <= 9; L++) {
      ph::DiffractiveNetwork u(Pu, Nu, L, allu, allu);
      const auto r = u.jacobian_rank(phases(Nu * L));
      std::printf(" %zu", r);
      if (r == 36 && first == 0) first = L;
    }
    std::printf("; full at L = %zu (the count N + (L − 1)(N − 1) ≥ N² gives N + 1 = 7; the monograph's bound 2N + 1 = 13)\n", first);
    s.require("phase masks reach every direction of U(6) at L = N + 1, the count's minimum, below the monograph's 2N + 1", first == Nu + 1);

    // The adjoint gradient against central differences, and the differential quadratic form.
    ph::DiffractiveNetwork net(P, N, 3, half, two);
    const auto ph3 = phases(N * 3);
    ph::DiffractiveNetwork::Field in(8);
    for (auto& v : in) v = Complex(rz.normal(), rz.normal());
    const std::vector<double> weights = {1.0, -0.7};
    const auto grad = net.gradient(in, ph3, weights);
    double worst = 0, scale = 0;
    for (std::size_t q = 0; q < ph3.size(); q++) {
      auto hi = ph3, lo = ph3;
      hi[q] += 1e-5, lo[q] -= 1e-5;
      const auto ih = net.intensities(in, hi), il = net.intensities(in, lo);
      const double fd = (weights[0] * (ih[0] - il[0]) + weights[1] * (ih[1] - il[1])) / 2e-5;
      worst = std::max(worst, std::fabs(fd - grad[q])), scale = std::max(scale, std::fabs(grad[q]));
    }
    s.check("the adjoint (time-reversed) gradient equals central differences (relative)", worst / scale, 1e-7);
    const auto Wm = net.matrix(ph3);
    const auto I = net.intensities(in, ph3);
    Complex quad = 0;
    for (std::size_t a = 0; a < 8; a++)
      for (std::size_t c = 0; c < 8; c++) {
        const Complex Q = std::conj(Wm[a]) * Wm[c] - std::conj(Wm[8 + a]) * Wm[8 + c];
        quad += std::conj(in[a]) * Q * in[c];
      }
    s.check("a differential pair reads the indefinite form u†(W₁†W₁ − W₂†W₂)u", std::abs(quad - (I[0] - I[1])) / (I[0] + I[1]), 1e-12);
  }

  // --- The relief mask's chromatic wrap ---
  {
    const double si = ph::wrap_depth(3.47, 1.65e-6, 3.47, 2.30e-6), silica = ph::wrap_depth(1.44, 1.65e-6, 1.44, 2.30e-6);
    const double c64 = ph::torus_coverage(si, 3.47, 1.65e-6, 3.47, 2.30e-6, 64), c256 = ph::torus_coverage(si, 3.47, 1.65e-6, 3.47, 2.30e-6, 256);
    std::printf("relief mask, 1.65 and 2.30 µm: wrap depth %.3f µm in silicon, %.2f µm in silica (monograph 2.36, 13.3); at that depth the pair of "
                "phases visits %.4f of 64² cells of the torus and %.4f of 256²\n",
                si * 1e6, silica * 1e6, c64, c256);
    s.require("the wrap depths are the monograph's (2.36 µm, 13.3 µm)", std::fabs(si * 1e6 - 2.36) < 0.005 && std::fabs(silica * 1e6 - 13.3) < 0.05);
    s.require("one height per pixel traces a curve on the torus: its coverage falls as the cells shrink", c256 < 0.5 * c64);
  }

  // --- Materials ---
  {
    ph::CoherentCorrelator cc(T, n, dev);
    ph::IncoherentCorrelator ic({T[0]}, n, dev);
    std::printf("critical raw materials: coherent correlator %zu, incoherent correlator %zu\n", cc.describe().materials.critical().size(),
                ic.describe().materials.critical().size());
    s.require("each correlator names four critical raw materials", cc.describe().materials.critical().size() == 4 && ic.describe().materials.critical().size() == 4);
  }

  return s.done();
}
