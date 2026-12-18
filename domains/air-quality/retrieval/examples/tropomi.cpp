// Numeric tables supplied by tropomi.py. All NO2 amounts in micromoles
// per square metre. No HDF5 dependency in the scientific library.
#include <air_quality/retrieval/footprints.hpp>

#include <iomanip>
#include <iostream>

namespace {
using namespace air_quality::retrieval;
template <class T> T read() {
  T x;
  if (!(std::cin >> x)) throw std::invalid_argument("expected TROPOMI input");
  return x;
}
Values vector_of(std::size_t n) {
  Values v(n);
  for (auto& x : v)
    x = read<double>();
  return v;
}
double mean(View v, View w) { return std::inner_product(v.begin(), v.end(), w.begin(), 0.); }
} // namespace

int main() {
  const auto n = read<std::size_t>();
  const auto a = vector_of(n + 1), b = vector_of(n + 1);
  std::vector<Footprint> geometry(read<std::size_t>());
  for (auto& f : geometry) {
    f.instant = read<std::int64_t>();
    f.area = read<double>();
    f.overlap = read<double>();
    const auto qa = read<int>();
    if (qa != 255) f.quality = qa / 100.;
    f.complete = read<int>() != 0;
  }
  const auto selected = screen(geometry, {0, 86400, .75});
  if (selected.indices.empty()) throw std::invalid_argument("no useable soundings");

  Values original, reconstructed, updated, lower, aloft;
  Errors independent;
  std::cout << std::setprecision(17);
  for (auto i : selected.indices) {
    if (read<std::size_t>() != i) throw std::invalid_argument("quality selection mismatch");
    const auto raw = read<double>(), precision = read<double>();
    const auto total = read<double>(), trop = read<double>(), cams = read<double>();
    const auto fitted = read<double>(), stripe = read<double>(), strat = read<double>(), strat_amf = read<double>();
    const auto surface = read<double>();
    const auto top = read<std::size_t>();
    const auto kernel = vector_of(n);
    const auto grid = Grid::hybrid(a, b, surface);
    const Troposphere model(kernel, total, trop, top);
    const auto base = separate(fitted, stripe, strat, strat_amf, trop);
    const auto adjusted = replace_amf(raw, trop, cams);
    // Equal unit partial columns placed in two pressure bands.
    // Use each footprint's pressure and kernel before spatial averaging.
    const Grid test({surface, .9 * surface, .5 * surface, .4 * surface, 0.});
    const Overlap mapping(test, grid);
    const auto response = model.observation().on_source(mapping);
    const double low = response(Values{1., 0., 0., 0.}), high = response(Values{0., 0., 1., 0.});
    std::cout << "pixel " << i << " " << base << " " << adjusted.vertical << " " << low << " " << high << "\n";
    original.push_back(raw);
    reconstructed.push_back(base);
    updated.push_back(adjusted.vertical);
    lower.push_back(low);
    aloft.push_back(high);
    independent.independent_sd.push_back(precision);
  }
  const auto& w = selected.weights;
  auto shared = independent;
  // Sensitivity case only. One additional common unit of standard error.
  shared.shared.push_back(Values(w.size(), 1.));
  std::cout << "summary " << w.size() << " " << selected.used_area << " " << selected.retained_fraction().value() << " "
            << selected.effective_count() << " " << mean(original, w) << " " << mean(reconstructed, w) << " "
            << mean(updated, w) << " " << mean(lower, w) << " " << mean(aloft, w) << " "
            << std::sqrt(independent.variance(w)) << " " << std::sqrt(shared.variance(w)) << "\n";
}
