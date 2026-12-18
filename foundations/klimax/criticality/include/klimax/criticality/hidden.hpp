// Stationary finite-state benchmark for the information lost in a readout.
#pragma once
#include "reversal.hpp"

namespace klimax::criticality::reversal {
using Rows = std::vector<Law>;

struct Hidden {
  Law stationary;
  Rows transition;  // row stochastic
  Rows detector;    // P(symbol | hidden state)
  Symbols parity{}; // empty means all hidden states even
};

struct Prediction {
  Law words;
  Measures measured;
  double hidden_one;
  double hidden_sampled;
  double hidden_full;
};

namespace detail {
inline void stochastic(Law& row, std::size_t expected) {
  if (row.size() != expected) throw std::invalid_argument("stochastic row length mismatch");
  long double total = 0;
  for (auto x : row) {
    if (!(x >= 0 && x <= 1)) throw std::invalid_argument("invalid probability");
    total += x;
  }
  if (std::abs(total - 1) > 1.e-12L) throw std::invalid_argument("row does not sum to one");
  for (auto& x : row)
    x /= total;
}

inline long double product(long double a, long double b) {
  const auto value = a * b;
  if (a > 0 && b > 0 && value == 0) throw std::underflow_error("lost positive path mass");
  return value;
}
inline Law step(const Law& v, const Rows& p) {
  Law out(v.size());
  for (std::size_t i = 0; i < v.size(); ++i)
    if (v[i] > 0)
      for (std::size_t j = 0; j < v.size(); ++j)
        out[j] += product(v[i], p[i][j]);
  return out;
}
inline Rows multiply(const Rows& left, const Rows& right) {
  Rows out;
  for (auto& row : left) {
    out.push_back(step(row, right));
    stochastic(out.back(), left.size());
  }
  return out;
}
inline Rows sample(Rows p, std::size_t stride) {
  Rows result;
  while (stride) {
    if (stride & 1) result = result.empty() ? p : multiply(result, p);
    stride >>= 1;
    if (stride) p = multiply(p, p);
  }
  return result;
}

inline void emit(const Alphabet& alphabet, const Rows& transition, const Rows& emissions, const Law& state,
                 std::size_t remaining, std::size_t prefix, Law& words) {
  Law next(state.size());
  for (std::size_t symbol = 0; symbol < alphabet.radix(); ++symbol) {
    long double mass = 0;
    for (std::size_t i = 0; i < state.size(); ++i) {
      next[i] = product(state[i], emissions[i][symbol]);
      mass += next[i];
    }
    if (!mass) continue;
    auto word = prefix * alphabet.radix() + symbol;
    if (remaining == 1)
      words[word] = mass;
    else
      emit(alphabet, transition, emissions, step(next, transition), remaining - 1, word, words);
  }
}

// D(path || reversed path) = D(one) + number of transitions * [D(pair)-D(one)].
inline double path(const Law& pi, const Rows& transition, const Symbols& parity, double one, std::size_t steps) {
  if (!steps || !std::isfinite(one)) return one;
  const auto n = pi.size();
  Law pairs(n * n);
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j)
      pairs[i * n + j] = product(pi[i], transition[i][j]);
  auto two = measure(pairs, [&](auto i) { return parity[i % n] * n + parity[i / n]; }).relative_entropy;
  if (two + 1.e-11 * std::max(1., one) < one)
    throw std::runtime_error("pair divergence smaller than single-state divergence");
  return one + steps * std::max(0., two - one);
}
} // namespace detail

// A memoryless detector must commute with the specified time reversal.
// This also allows velocity-like symbols that change sign upon reversal.
inline Prediction predict(const Alphabet& alphabet, Hidden model, std::size_t stride = 1) {
  const auto n = model.stationary.size();
  if (n == 0 || n > 1024 || model.transition.size() != n || model.detector.size() != n)
    throw std::invalid_argument("invalid hidden model dimensions");
  if (!stride || stride > 1000000) throw std::invalid_argument("sampling stride outside [1,1000000]");
  auto parity = detail::check(n, std::move(model.parity));
  detail::stochastic(model.stationary, n);
  for (std::size_t i = 0; i < n; ++i) {
    detail::stochastic(model.transition[i], n);
    detail::stochastic(model.detector[i], alphabet.radix());
  }
  const auto after = detail::step(model.stationary, model.transition);
  for (std::size_t i = 0; i < n; ++i) {
    if (std::abs(after[i] - model.stationary[i]) > 1e-11L * std::max(after[i], model.stationary[i]))
      throw std::invalid_argument("nonstationary initial law");
    for (std::size_t j = 0; j < alphabet.radix(); ++j) {
      const auto x = model.detector[i][j], y = model.detector[parity[i]][alphabet.flip(j)];
      if (std::abs(x - y) > 1.e-12L * std::max(x, y)) throw std::invalid_argument("detector does not respect reversal");
    }
  }
  auto transition = detail::sample(model.transition, stride);
  const auto steps = alphabet.length() - 1;
  const auto one = detail::measure(model.stationary, [&](auto i) { return parity[i]; }).relative_entropy;
  auto sampled = detail::path(model.stationary, transition, parity, one, steps);
  auto full = detail::path(model.stationary, model.transition, parity, one, steps * stride);
  Law words(alphabet.size());
  detail::emit(alphabet, transition, model.detector, model.stationary, alphabet.length(), 0, words);
  auto observed = measure(alphabet, words);
  return {std::move(words), observed, one, sampled, full};
}
} // namespace klimax::criticality::reversal
