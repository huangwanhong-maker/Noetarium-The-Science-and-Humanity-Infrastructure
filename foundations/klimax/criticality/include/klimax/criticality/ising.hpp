// Exact density of states of a periodic square-lattice Ising rectangle.
// Unit ferromagnetic coupling and zero external field. Both directed
// positive lattice steps from each site are bonds (also for length 2).
#pragma once

#include <klimax/criticality/equilibrium.hpp>
#include <bit>

namespace klimax::criticality {

// Row transfer with frontier bits, integer coefficients for domain walls
// and spin counts, and the first row retained to close the torus. Cyclic
// rotations of that row give the same joint histogram. At most 63 spins
// ensures that the sum of all counts fits in an unsigned 64-bit integer.
inline Histogram ising_torus(std::size_t width, std::size_t height) {
  if (width > height) std::swap(width, height);
  if (width < 2 || width > 7 || height > 63 / width)
    throw std::invalid_argument(
        "criticality: need a periodic lattice of 2 to 63 sites per side and at most 63 sites in total");
  const std::size_t sites = width * height, states = std::size_t{1} << width, mask = states - 1;
  const std::size_t stride = 2 * sites + 1;
  const auto rotate = [&](std::size_t row) { return ((row << 1) & mask) | (row >> (width - 1)); };
  const auto count = [](std::size_t row) { return static_cast<std::size_t>(std::popcount(row)); };
  std::vector<std::uint64_t> coefficients(stride * (sites + 1));
  struct Layer {
    std::vector<std::uint64_t> values;
    std::vector<std::size_t> active;
    explicit Layer(std::size_t capacity) : values(capacity) {}
    void add(std::size_t i, std::uint64_t weight) {
      if (!values[i]) active.push_back(i);
      values[i] += weight;
    }
    void clear() {
      for (auto i : active)
        values[i] = 0;
      active.clear();
    }
  };
  Layer current(coefficients.size() * states), next(coefficients.size() * states);
  for (std::size_t first = 0; first < states; ++first) {
    std::size_t copies = 1, least = first;
    for (auto row = rotate(first); row != first; row = rotate(row)) {
      least = std::min(least, row);
      ++copies;
    }
    if (least != first) continue;
    const auto start = count(first) * stride + count(first ^ rotate(first));
    current.add(start * states + first, copies);
    for (std::size_t y = 1; y < height; ++y)
      for (std::size_t x = 0; x < width; ++x) {
        const std::size_t flag = std::size_t{1} << x;
        for (auto i : current.active) {
          const auto row = i & mask;
          // Columns left of x have already advanced. In column x the
          // frontier still carries the northern spin.
          for (std::size_t bit = 0; bit < 2; ++bit) {
            auto walls = ((row >> x) & 1) ^ bit;
            if (x) walls += ((row >> (x - 1)) & 1) ^ bit;
            if (x == width - 1) walls += (row & 1) ^ bit;
            const auto updated = (row & ~flag) | (bit << x);
            next.add((i / states + walls + bit * stride) * states + updated, current.values[i]);
          }
        }
        current.clear();
        std::swap(current, next);
      }
    for (auto i : current.active)
      coefficients[i / states + count((i & mask) ^ first)] += current.values[i];
    current.clear();
  }
  Histogram result{sites, 0, {}};
  for (std::size_t i = 0; i < coefficients.size(); ++i)
    if (coefficients[i])
      result.bins.push_back({2.0 * static_cast<double>(i % stride) - 2.0 * static_cast<double>(sites),
                             2.0 * static_cast<double>(i / stride) - static_cast<double>(sites), coefficients[i]});
  return result;
}

} // namespace klimax::criticality
