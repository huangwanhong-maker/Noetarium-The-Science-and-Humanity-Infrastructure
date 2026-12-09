// What transcriptional bursting does to a cell's readout: a gene as a noisy analogue sensor, and the number
// of cells a threshold needs (substrates/living/_additions-cellular.md).
//
// The laws are physis's (physis/chemistry/gene_expression.hpp: the two-state telegraph promoter and the
// messenger–protein pair), read here as the monograph's ch47 reads them:
//
//   F_m = 1 + β μ/((α+β)(α+β+1))                     the messenger's Fano factor (eq. ch47_mrna_fano)
//   F_p = 1 + b/(1+κ) + b β μ (α+β+1+κ)/(…)          the protein's (eq. ch47_prot_fano)
//   P(m) = ∫₀¹ Poisson(μθ) Beta(α, β)(θ) dθ          the Beta–Poisson mixture (eq. ch47_beta_poisson)
//   bimodal ⟺ α < 1 and β < 1                        in the large-burst limit (eq. ch47_bimodal_cond)
//   η²_ext = Cov(P₁,P₂)/p̄², η²_int = E[(P₁−P₂)²]/(2p̄²)   two reporters (eq. ch47_dual_ident)
//   b* = √(E_mRNA/E_prot)                            the burst size that is least noisy for a given power
//                                                    (eq. ch47_opt_btr)
//
// The computing reading. A cell that reports an analyte by a protein count decides a threshold with an error
// set by its Fano factor, not by its mean alone; a population of N cells decides it better, the error falling
// as the central limit theorem says. What the simulator answers is that number of cells, for a declared
// separation and a declared error, which is what a field assay must carry.
//
// Noise comes only from calx's keyed streams, through physis's Gillespie simulation of the same network.
//
// Limits (declared): one gene, no feedback (ch47's part 3 warns that moment closure fails with feedback, and
// nothing here closes moments); the extrinsic state is a declared gamma factor on the drive, not a model of
// the cell cycle or the ribosome pool; the readout is the protein count itself, with no optics; a cell's
// decision is a single threshold, not ch46's three-bit state. Checks: tests/check_bursting.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

#include <calx/random/stream.hpp>

#include <physis/chemistry/gene_expression.hpp>
#include <physis/statistical_mechanics/master_equation.hpp>

#include <physical_computing/living/cell_energy.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::living {

// A bursting gene read as a sensor.
struct BurstyGene {
  physis::chemistry::TwoStage law;  // the promoter and the messenger–protein pair

  // ch47's dimensionless groups.
  double promoter_on() const { return law.promoter.alpha(); }       // α_m
  double promoter_off() const { return law.promoter.beta(); }       // β_m
  double messenger_scale() const { return law.promoter.scale(); }   // μ_m
  double translational_burst() const { return law.translational_burst(); }  // b_tr
  double decay_ratio() const { return law.decay_ratio(); }          // κ
  // ch47's bimodality criterion in the large-burst limit.
  bool bimodal() const { return promoter_on() < 1 && promoter_off() < 1; }

  // The exact stationary law of the messenger count, from the truncated generator (physis's GTH).
  std::vector<double> messenger_law(std::size_t cap) const {
    const auto k = law.promoter.generator(cap);
    const auto pi = physis::statistical_mechanics::stationary(k);
    std::vector<double> p(cap + 1, 0.0);
    for (std::size_t m = 0; m <= cap; m++) p[m] = pi[2 * m] + pi[2 * m + 1];  // over the promoter's two states
    return p;
  }
  // The Beta–Poisson mixture of eq. ch47_beta_poisson at m: an independent route to the same law. The Beta
  // density is singular at both ends when α < 1 or β < 1, so the integral is split at θ = 1/2 and each half
  // substituted (θ = (ct)^{1/α} on the left, 1 − θ = (du)^{1/β} on the right), which absorbs the singular
  // factor exactly and leaves a smooth integrand for the midpoint rule, whose error is then O(nodes⁻²).
  double beta_poisson(long long m, std::size_t nodes = 4000) const {
    const double a = promoter_on(), b = promoter_off(), mu = messenger_scale();
    const double log_beta = std::lgamma(a) + std::lgamma(b) - std::lgamma(a + b);
    const double log_factorial = std::lgamma(static_cast<double>(m) + 1);
    const auto poisson = [&](double theta) {
      if (theta <= 0) return m == 0 ? 1.0 : 0.0;
      return std::exp(static_cast<double>(m) * std::log(mu * theta) - mu * theta - log_factorial);
    };
    const double c = std::pow(0.5, a), d = std::pow(0.5, b);
    double left = 0, right = 0;
    for (std::size_t i = 0; i < nodes; i++) {
      const double x = (static_cast<double>(i) + 0.5) / static_cast<double>(nodes);
      const double theta_left = std::pow(c * x, 1 / a);
      left += poisson(theta_left) * std::pow(1 - theta_left, b - 1);
      const double theta_right = 1 - std::pow(d * x, 1 / b);
      right += poisson(theta_right) * std::pow(theta_right, a - 1);
    }
    return (c * left / a + d * right / b) / (static_cast<double>(nodes) * std::exp(log_beta));
  }
  // The chance of no messenger at all, and the Poisson of the same mean: ch47's Jensen inequality.
  double silence(std::size_t cap = 200) const { return messenger_law(cap)[0]; }
  double poisson_silence() const { return std::exp(-law.promoter.mean()); }

  // The local maxima of the exact messenger law, m = 0 counted when the law falls from it: a slow promoter
  // gives two (an OFF peak at zero and an ON peak near μ), a fast one gives a single peak.
  std::vector<std::size_t> modes(std::size_t cap = 200) const {
    const auto p = messenger_law(cap);
    std::vector<std::size_t> at;
    if (p.size() > 1 && p[0] > p[1]) at.push_back(0);
    for (std::size_t m = 1; m + 1 < p.size(); m++)
      if (p[m] > p[m - 1] && p[m] >= p[m + 1] && p[m] > 1e-12) at.push_back(m);
    return at;
  }

  // One cell's protein count at a stationary time, by physis's Gillespie simulation on a keyed stream.
  // The species are G0, G1, M, P in that order (physis::chemistry::TwoStage::network).
  long long sample_protein(std::uint64_t seed, std::uint64_t run, double settle) const {
    const auto net = law.network();
    const physis::chemistry::State start{1, 0, 0, 0};  // the promoter off, no messenger, no protein
    calx::random::Stream s(seed, 2, run, 0);
    std::vector<double> times;
    std::vector<physis::chemistry::State> states;
    physis::chemistry::gillespie(net, start, settle, s, times, states);
    return states.back()[3];
  }
  std::vector<long long> sample_proteins(std::uint64_t seed, std::size_t cells, double settle) const {
    std::vector<long long> out(cells);
    for (std::size_t c = 0; c < cells; c++) out[c] = sample_protein(seed, c, settle);
    return out;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "living", d.substrate = "a bursting reporter gene in a bacterium";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"the analyte, through the promoter's on rate", "1/s"}};
    d.outputs = {{"the protein count in one cell", "molecules"}, {"cells needed for a decision", "cells"}};
    d.materials.materials = {{"plasmid or chromosomal DNA", "the reporter gene and its promoter"},
                             {"growth medium", "carbon, nitrogen and salts"}};
    d.materials.hazards = {"engineered organism: containment, Tier I or II"};
    d.materials.reuse = computer::Reuse::degrades_with_use;
    d.model = "physis's telegraph gene expression, read as the monograph's ch47 reads it";
    d.limits = {"one gene, no feedback", "the extrinsic state a declared factor", "no optics in the readout"};
    return d;
  }
};

// Two reporters under one shared extrinsic factor: ch47's identification of intrinsic and extrinsic noise.
struct DualReporter {
  double mean_drive = 200;      // p̄ at the average extrinsic state, in molecules
  double extrinsic_spread = 0.2;  // the coefficient of variation of the shared factor (declared)
  double fano = 11;             // the intrinsic Fano factor of each reporter at a fixed extrinsic state

  // A pair of counts for one cell: a shared factor of mean 1 and the declared spread (a gamma of shape
  // 1/cv², so that its coefficient of variation is exactly cv), then two draws that are conditionally
  // independent negative binomials of that mean and the declared Fano factor. A negative binomial of mean
  // m and Fano factor F is a Poisson of mean (F − 1)·Γ(m/(F − 1)), which gives variance m F exactly.
  std::pair<double, double> sample(std::uint64_t seed, std::uint64_t run) const {
    if (!(fano > 1) || !(extrinsic_spread > 0) || !(mean_drive > 0))
      throw std::invalid_argument("physical_computing::living::DualReporter::sample: F > 1, cv > 0, p̄ > 0");
    calx::random::Stream s(seed, 3, run, 0);
    const double shape = 1 / (extrinsic_spread * extrinsic_spread);
    const double factor = s.gamma(shape) / shape;
    const double mean = mean_drive * factor, b = fano - 1;
    const auto draw = [&]() { return static_cast<double>(s.poisson(b * s.gamma(mean / b))); };
    return {draw(), draw()};
  }
  // ch47's eq. (dual_ident) applied to a sample.
  struct Noise {
    double intrinsic = 0, extrinsic = 0, total = 0, mean = 0;
  };
  Noise measure(std::uint64_t seed, std::size_t cells) const {
    double s1 = 0, s2 = 0, s11 = 0, s12 = 0, s22 = 0, sdiff = 0;
    for (std::size_t c = 0; c < cells; c++) {
      const auto [a, b] = sample(seed, c);
      s1 += a, s2 += b, s11 += a * a, s12 += a * b, s22 += b * b, sdiff += (a - b) * (a - b);
    }
    const double n = static_cast<double>(cells);
    const double m1 = s1 / n, m2 = s2 / n, mean = 0.5 * (m1 + m2);
    Noise out;
    out.mean = mean;
    out.extrinsic = (s12 / n - m1 * m2) / (mean * mean);
    out.intrinsic = (sdiff / n) / (2 * mean * mean);
    out.total = 0.5 * ((s11 / n - m1 * m1) + (s22 / n - m2 * m2)) / (mean * mean);
    return out;
  }
};

// Reading a threshold from bursting cells.
struct ThresholdReadout {
  double low_mean = 100;   // the protein count a cell holds below the threshold (molecules)
  double high_mean = 200;  // and above it
  double fano = 11;        // the Fano factor of each, from the bursting law

  // The error of a decision from one cell, by the normal approximation with the midpoint as the rule.
  double single_cell_error() const {
    const double cut = 0.5 * (low_mean + high_mean);
    const double z_low = (cut - low_mean) / std::sqrt(fano * low_mean);
    const double z_high = (high_mean - cut) / std::sqrt(fano * high_mean);
    const auto tail = [](double z) { return 0.5 * std::erfc(z / std::sqrt(2.0)); };
    return 0.5 * (tail(z_low) + tail(z_high));
  }
  // The error from the mean of N cells: the same rule with the variances divided by N.
  double pooled_error(double cells) const {
    if (!(cells >= 1)) throw std::invalid_argument("physical_computing::living::ThresholdReadout::pooled_error: one cell or more");
    const double cut = 0.5 * (low_mean + high_mean);
    const double z_low = (cut - low_mean) / std::sqrt(fano * low_mean / cells);
    const double z_high = (high_mean - cut) / std::sqrt(fano * high_mean / cells);
    const auto tail = [](double z) { return 0.5 * std::erfc(z / std::sqrt(2.0)); };
    return 0.5 * (tail(z_low) + tail(z_high));
  }
  // The fewest cells whose pooled error is at most `target`, by doubling and then bisecting.
  double cells_needed(double target) const {
    if (!(target > 0 && target < 0.5)) throw std::invalid_argument("physical_computing::living::ThresholdReadout::cells_needed: 0 < target < 1/2");
    double hi = 1;
    while (pooled_error(hi) > target && hi < 1e12) hi *= 2;
    double lo = hi / 2;
    for (int k = 0; k < 200; k++) {
      const double m = 0.5 * (lo + hi);
      (pooled_error(m) > target ? lo : hi) = m;
    }
    return hi;
  }
};

// The burst size that is least noisy for a given metabolic power: ch47's eq. (opt_btr).
struct BurstEconomy {
  AtpLedger atp;
  double protein_length = 300;
  double transcript_length = 1000;

  double messenger_energy() const { return atp.energy_per_transcript(transcript_length); }
  double protein_energy() const { return atp.energy_per_protein(protein_length); }
  double optimal_burst() const { return std::sqrt(messenger_energy() / protein_energy()); }
  // η²(b) (γ_p/P)⁻¹ = E_p + E_m + E_p b + E_m/b: the shape of eq. ch47_eta_of_b, in joules.
  double noise_shape(double burst) const {
    if (!(burst > 0)) throw std::invalid_argument("physical_computing::living::BurstEconomy::noise_shape: b > 0");
    return protein_energy() + messenger_energy() + protein_energy() * burst + messenger_energy() / burst;
  }
  double least_noise_shape() const {
    const double a = std::sqrt(protein_energy()), b = std::sqrt(messenger_energy());
    return (a + b) * (a + b);
  }
};

}  // namespace physical_computing::living
