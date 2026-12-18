// Radio pulses, cosmological electron columns and BAO distance derivatives.
#include <astronomy/cosmology/burst_search.hpp>
#include <astronomy/cosmology/burst_population.hpp>
#include <astronomy/cosmology/dispersion.hpp>
#include <astronomy/cosmology/expansion.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

namespace {
namespace cosmo = astronomy::cosmology;
namespace radio = cosmo::frb;
namespace ex = cosmo::expansion;

auto table(const char* path, const char* header) {
  std::ofstream file(path);
  file.exceptions(std::ios::badbit | std::ios::failbit);
  file << std::setprecision(15) << header << '\n';
  return file;
}

void burst() {
  // Integrated sub-bin exposures in a flat-spectrum rectangular pulse.
  constexpr double cadence = 2., onset = 35., width = 8., dm = 75., high = 1.65;
  std::mt19937 random(39);
  std::normal_distribution<double> gaussian;
  auto pixels = table("channels.csv", "ghz,time,intensity");
  std::vector<radio::RadioChannel> channels;
  for (int band = 0; band < 64; ++band) {
    const double ghz = high - .01 * band;
    const double t0 = onset + radio::delay_ms(dm, ghz, high);
    radio::RadioChannel c{ghz, {}, {}};
    for (int bin = 0; bin < 144; ++bin) {
      const double t = bin * cadence;
      const double overlap = std::max(0., std::min(t + cadence, t0 + width) - std::max(t, t0)) / cadence;
      const bool masked = (band >= 32 && band <= 34) || (bin >= 59 && bin <= 60);
      const double signal = masked ? std::numeric_limits<double>::quiet_NaN() : gaussian(random) + 3 * overlap;
      c.intensity.push_back(signal);
      c.weight.push_back(masked ? 0 : 1);
      pixels << ghz << ',' << t + cadence / 2 << ',' << signal << '\n';
    }
    channels.push_back(std::move(c));
  }
  const radio::BurstSearch search(channels, cadence, 55);
  auto scores = table("scores.csv", "dm,start,snr");
  double peak = -1, best_dm = 0, best_start = 0;
  for (int i = -80; i <= 80; ++i)
    for (int j = -60; j <= 60; ++j) {
      const double trial = dm + i * .25, start = onset + j * .5;
      const auto fit = search.evaluate(trial, start, width);
      scores << trial << ',' << start << ',' << (fit ? fit->snr : std::numeric_limits<double>::quiet_NaN()) << '\n';
      if (fit && fit->snr > peak) {
        peak = fit->snr;
        best_dm = trial;
        best_start = start;
      }
    }
  if (std::abs(best_dm - dm) > 1 || std::abs(best_start - onset) > 1) throw std::runtime_error("pulse recovery failed");
}

void electrons() {
  const cosmo::Recombination history(cosmo::planck_2018());
  auto evolution = table("columns.csv", "z,dm,tau");
  for (int i = 0; i <= 200; ++i) {
    const double z = .06 * i;
    const auto c = radio::column(history, 0, z, .84);
    evolution << z << ',' << c.dispersion << ',' << c.optical_depth << '\n';
  }
  const double mean = radio::column(history, 0, .65, .84).dispersion;
  const radio::BurstPopulation model(.65, mean, .24, 130, .85);
  const radio::Selection cuts{500., 850.};
  auto populations = table("selection.csv", "dm,pdf,detected,cosmic,scatter,completeness");
  const double probability = model.probability(cuts);
  double norm = 0;
  for (int i = 0; i <= 650; ++i) {
    const double dm = 100. + 2 * i;
    const auto sample = model.partition(dm);
    const double selected = std::exp(model.log_likelihood(dm, cuts));
    norm += (dm == cuts.low || dm == cuts.high ? 1 : 2) * selected;
    populations << dm << ',' << std::exp(sample.log_density) << ',' << selected << ',' << sample.cosmic_mean << ','
                << sample.cosmic_sigma << ',' << probability << '\n';
  }
  if (std::abs(norm - 1) > 1e-4) throw std::runtime_error("conditional density normalization failed");
}

void distances(const std::filesystem::path& path) {
  const auto data = cosmo::Oscillations::read((path / "mean.txt").string(), (path / "covariance.txt").string());
  auto samples = table("locations.csv", "z");
  for (const auto& p : data.points())
    if (p.kind == ex::Kind::along) samples << p.z << '\n';
  auto curves = table("geometry.csv", "kernel,z,mean,sd,cubic,cubic_sd");
  for (int i : {0, 1}) {
    const ex::Reconstruction model(data, {2., 2., .65, i ? ex::Kernel::matern52 : ex::Kernel::gaussian});
    if (model.size() != 12) throw std::runtime_error("expected the DESI DR2 anisotropic data");
    for (int j = 40; j <= 240; ++j) {
      const double z = j / 100.;
      const auto tests = ex::consistency(model.local(z));
      curves << i << ',' << z << ',' << tests.flat.mean << ',' << std::sqrt(tests.flat.variance) << ','
             << tests.homogeneous.mean << ',' << std::sqrt(tests.homogeneous.variance) << '\n';
    }
  }
}
} // namespace

int main(int argc, char** argv) {
  if (argc != 2) return 2;
  burst();
  electrons();
  distances(argv[1]);
}
