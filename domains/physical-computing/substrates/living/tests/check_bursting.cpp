// Checks of bursting as a limit on a cell's readout (bursting.hpp).
//
// - The exact messenger law from the truncated generator and the Beta–Poisson mixture of ch47's eq.
//   (beta_poisson) agree term by term: two routes to one law.
// - Its Fano factor is ch47's eq. (mrna_fano), and the protein's is eq. (prot_fano), both held to physis's
//   exact stationary moments.
// - The silence probability exceeds the Poisson of the same mean (ch47's Jensen step), and where α < 1 and
//   β < 1 the exact law has two modes, a silent one at m = 0 and an ON one near μ, as eq. (bimodal_cond)
//   says of its continuum limit; a fast promoter has one.
// - Simulated cells reproduce the exact protein mean and Fano factor on keyed streams.
// - Two reporters identify the intrinsic and extrinsic noise by ch47's eq. (dual_ident), each within its
//   Monte Carlo error of the construction's own η²_int = F/p̄ and η²_ext = cv².
// - A single cell decides a twofold threshold at about one error in ten; the pooled error falls like the
//   central limit theorem, so a hundredth of error needs only a few cells at that separation.
// - The burst size that is least noisy for a given power is √(E_mRNA/E_prot), which on ch50's ledger is
//   about 1.2 proteins a transcript, far below the twenty or more a cell runs at.

#include <physical_computing/living/bursting.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <vector>

#include <physis/chemistry/gene_expression.hpp>

using namespace physical_computing;

namespace {

living::BurstyGene gene(double k_on, double k_off, double k_m, double gamma_m, double k_p, double gamma_p) {
  living::BurstyGene g;
  g.law.promoter = {k_on, k_off, k_m, gamma_m};
  g.law.k_p = k_p, g.law.gamma_p = gamma_p;
  return g;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // 1. Two routes to the messenger law.
  {
    const auto g = gene(0.6, 0.9, 12, 1, 5, 0.5);
    const auto exact = g.messenger_law(120);
    double worst = 0, total = 0;
    for (long long m = 0; m <= 40; m++) {
      worst = std::max(worst, std::fabs(exact[static_cast<std::size_t>(m)] - g.beta_poisson(m)));
      total += exact[static_cast<std::size_t>(m)];
    }
    s.check("bursting: the generator's law and the Beta–Poisson mixture agree", worst, 1e-7);
    s.check("bursting: and the law is normalised over the truncation", total - 1, 1e-6);
  }

  // 2. The two Fano factors.
  {
    double worst_m = 0, worst_p = 0;
    for (const auto& g : {gene(1, 4, 20, 1, 5, 0.5), gene(0.3, 0.3, 8, 1, 2, 0.1), gene(5, 1, 30, 1, 10, 2)}) {
      const auto moments = physis::chemistry::two_stage_moments(g.law);
      worst_m = std::max(worst_m, std::fabs(g.law.promoter.fano() - moments.mrna_fano()));
      worst_p = std::max(worst_p, std::fabs(g.law.protein_fano() - moments.protein_fano()));
    }
    s.check("bursting: ch47's messenger Fano factor is the exact stationary one", worst_m, 1e-12);
    s.check("bursting: and its protein Fano factor too", worst_p, 1e-11);
  }

  // 3. Silence and bimodality.
  {
    const auto slow = gene(0.3, 0.4, 40, 1, 1, 1);   // α, β < 1: ch47's bimodal case
    const auto fast = gene(6.0, 8.0, 40, 1, 1, 1);   // α, β > 1: unimodal
    s.require("bursting: the silence probability exceeds the Poisson of the same mean",
              slow.silence(400) > slow.poisson_silence() && fast.silence(400) > fast.poisson_silence());
    s.require("bursting: ch47's criterion calls the slow promoter bimodal and the fast one not",
              slow.bimodal() && !fast.bimodal());
    const auto slow_modes = slow.modes(400), fast_modes = fast.modes(400);
    s.require("bursting: the slow promoter's exact law has two modes, one of them at no messenger at all",
              slow_modes.size() == 2 && slow_modes[0] == 0);
    s.require("bursting: its ON mode sits near μ",
              std::fabs(static_cast<double>(slow_modes[1]) / slow.messenger_scale() - 1) < 0.25);
    s.require("bursting: and a tenth of the cells or more are silent", slow.messenger_law(400)[0] > 0.1);
    s.require("bursting: the fast promoter's law has one mode, away from zero",
              fast_modes.size() == 1 && fast_modes[0] > 0);
  }

  // 4. Simulated cells against the exact moments.
  {
    const auto g = gene(1, 4, 20, 1, 5, 0.5);
    const auto moments = physis::chemistry::two_stage_moments(g.law);
    const std::size_t cells = 400;
    const auto counts = g.sample_proteins(21, cells, 60);  // 30 protein lifetimes to settle
    double mean = 0;
    for (long long c : counts) mean += static_cast<double>(c);
    mean /= static_cast<double>(cells);
    double variance = 0;
    for (long long c : counts) variance += (static_cast<double>(c) - mean) * (static_cast<double>(c) - mean);
    variance /= static_cast<double>(cells - 1);
    const double error = std::sqrt(moments.protein_variance() / static_cast<double>(cells));
    s.check("bursting: simulated cells hold the exact protein mean", mean - moments.p, 3 * error, "molecules");
    const double fano_error = moments.protein_fano() * std::sqrt(2.0 / static_cast<double>(cells - 1));
    s.check("bursting: and its Fano factor", variance / mean - moments.protein_fano(), 4 * fano_error);
  }

  // 5. Two reporters.
  {
    living::DualReporter r;
    r.mean_drive = 200, r.extrinsic_spread = 0.2, r.fano = 11;
    const std::size_t cells = 4000;
    const auto measured = r.measure(31, cells);
    const double intrinsic = r.fano / r.mean_drive;                       // F/p̄ exactly
    const double extrinsic = r.extrinsic_spread * r.extrinsic_spread;     // cv² exactly
    s.check("dual reporters: the mean is the construction's", measured.mean / r.mean_drive - 1, 0.03);
    s.check("dual reporters: the intrinsic noise is F/p̄", measured.intrinsic / intrinsic - 1, 0.1);
    s.check("dual reporters: the extrinsic noise is cv²", measured.extrinsic / extrinsic - 1, 0.1);
    s.check("dual reporters: and they sum to the total", measured.intrinsic + measured.extrinsic - measured.total,
            0.02 * measured.total);
    living::DualReporter brighter = r;
    brighter.mean_drive = 2000;
    const auto bright = brighter.measure(32, cells);
    s.require("dual reporters: the intrinsic part falls with the mean and the extrinsic part does not",
              bright.intrinsic < 0.2 * measured.intrinsic && std::fabs(bright.extrinsic / measured.extrinsic - 1) < 0.2);
  }

  // 6. The threshold.
  {
    living::ThresholdReadout t;
    t.low_mean = 100, t.high_mean = 200, t.fano = 11;
    const double one = t.single_cell_error();
    s.require("threshold: one bursting cell errs about once in ten", one > 0.05 && one < 0.2);
    s.check("threshold: a hundred cells err far less", t.pooled_error(100) / one - 0.0, 1e-3);
    // The pooled error is the single-cell rule with the spread divided by √N: at four cells the z doubles.
    const double z = (0.5 * (t.high_mean - t.low_mean)) / std::sqrt(t.fano * t.low_mean);
    const double expected = 0.5 * (0.5 * std::erfc(2 * z / std::sqrt(2.0)) +
                                   0.5 * std::erfc(2 * (0.5 * (t.high_mean - t.low_mean)) / std::sqrt(t.fano * t.high_mean) / std::sqrt(2.0)));
    s.check("threshold: four cells halve the spread, as the normal law says", t.pooled_error(4) - expected, 1e-12);
    const double needed = t.cells_needed(0.01);
    s.require("threshold: a hundredth of error needs a few cells", needed > 2 && needed < 10);
    s.check("threshold: and that many cells do reach it", t.pooled_error(needed) - 0.01, 1e-6);
    living::ThresholdReadout quiet = t;
    quiet.fano = 1;  // the Poisson floor: no bursting
    s.require("threshold: without bursting one cell does better", quiet.single_cell_error() < 0.3 * one);
  }

  // 7. The burst size that is least noisy.
  {
    const living::BurstEconomy e;
    const double best = e.optimal_burst();
    s.check("burst economy: the optimum is √(E_mRNA/E_prot)",
            best - std::sqrt(e.messenger_energy() / e.protein_energy()), 1e-15);
    s.check("burst economy: which on ch50's ledger is 1.22 proteins a transcript", best - 1.2171, 1e-3);
    s.check("burst economy: and its noise is (√E_prot + √E_mRNA)²", e.noise_shape(best) - e.least_noise_shape(), 1e-30, "J");
    s.require("burst economy: nothing beats it", e.noise_shape(0.5 * best) > e.least_noise_shape() &&
                                                    e.noise_shape(2 * best) > e.least_noise_shape());
    s.require("burst economy: a cell's twenty proteins a transcript are far above it",
              e.noise_shape(20) > 2 * e.least_noise_shape());
  }

  // The description.
  {
    const auto d = living::BurstyGene().describe();
    s.require("bursting: the description answers in cells", d.outputs.size() == 2 && d.outputs[1].unit == "cells");
  }

  return s.done();
}
