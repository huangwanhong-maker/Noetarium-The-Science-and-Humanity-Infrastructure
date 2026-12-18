// Algebraic quartet diagnostics for aggregate binary pattern frequencies.
// A pattern is an integer 0..15 with taxon 0 in the most significant bit.
#pragma once
#include <morphe/algebra/tensor.hpp>
#include <array>
#include <bit>
#include <cstdint>
#include <random>

namespace evolution::phylogeny::quartet {
using morphe::algebra::tensor::Matrix;
using morphe::algebra::tensor::Q;
using morphe::algebra::tensor::Tensor;
using Z = morphe::arithmetic::Integer;
using Distribution = std::array<Q, 16>;
using Counts = std::array<uint64_t, 16>;
using Parameters = std::array<Q, 5>; // four pendant fidelities, then the internal one
constexpr std::array<std::array<size_t, 4>, 3> splits{{{0, 1, 2, 3}, {0, 2, 1, 3}, {0, 3, 1, 2}}};

inline unsigned bit(size_t i) {
  if (i >= 4) throw std::out_of_range("taxon index");
  return 8u >> i;
}
inline void check(const Distribution& p) {
  Q sum;
  for (auto& x : p) {
    if (x < 0) throw std::invalid_argument("negative probability");
    sum += x;
  }
  if (sum != 1) throw std::invalid_argument("probabilities must sum to one");
}
inline Distribution frequencies(const Counts& c) {
  Z n;
  for (auto x : c)
    n += Z(x);
  if (n.is_zero()) throw std::domain_error("no observed patterns");
  Distribution p;
  for (size_t i = 0; i < c.size(); i++)
    p[i] = Q(Z(c[i]), n);
  return p;
}
// Self inverse up to a factor of 16.
inline Distribution walsh(Distribution p) {
  for (unsigned h = 1; h < 16; h *= 2)
    for (unsigned i = 0; i < 16; i++)
      if (!(i & h)) {
        auto a = p[i], b = p[i + h];
        p[i] = a + b;
        p[i + h] = a - b;
      }
  return p;
}
inline Distribution cfn(size_t split, const Parameters& theta) {
  auto [a, b, c, d] = splits.at(split);
  for (auto& x : theta)
    if (x < 0 || x > 1) throw std::domain_error("fidelity outside [0,1]");
  Distribution w{};
  for (unsigned m = 0; m < 16; m++)
    if (!(std::popcount(m) % 2)) {
      Q q = 1;
      for (unsigned i = 0; i < 4; i++)
        if (m & bit(i)) q *= theta[i];
      if (std::popcount(m & (bit(a) | bit(b))) == 1) q *= theta[4];
      w[m] = q;
    }
  auto p = walsh(w);
  for (auto& x : p)
    x /= 16;
  return p;
}

// Positive-fidelity inverse. Recover squares, then verify all Fourier
// coordinates including odd moments and the sign omitted by squaring.
inline std::optional<Parameters> recover_positive(size_t split, const Distribution& p) {
  check(p);
  const auto w = walsh(p);
  auto [a, b, c, d] = splits.at(split);
  auto pair = [&](size_t i, size_t j) { return w[bit(i) | bit(j)]; };
  for (size_t i = 0; i < 4; i++)
    for (size_t j = 0; j < i; j++)
      if (pair(i, j) <= 0) return std::nullopt;
  Parameters v;
  v[a] = pair(a, b) * pair(a, c) / pair(b, c);
  v[b] = pair(a, b) * pair(b, c) / pair(a, c);
  v[c] = pair(c, d) * pair(a, c) / pair(a, d);
  v[d] = pair(c, d) * pair(a, d) / pair(a, c);
  v[4] = pair(a, c) * pair(b, d) / (pair(a, b) * pair(c, d));
  for (auto& f : v)
    if (f <= 0 || f > 1) return std::nullopt;
  auto predicted = walsh(cfn(split, v));
  for (size_t i = 0; i < w.size(); i++)
    if (w[i] < 0 || w[i] * w[i] != predicted[i]) return std::nullopt;
  return v;
}

struct Score {
  size_t rank;
  Q sum_squared_minors;
  Q fourier_residual;
};
inline Score score(size_t split, const Distribution& p) {
  check(p);
  auto [a, b, c, d] = splits.at(split);
  auto m = Tensor({2, 2, 2, 2}, std::vector<Q>(p.begin(), p.end())).flatten({a, b});
  Q sum;
  for (size_t i = 0; i < 4; i++)
    for (size_t j = 0; j < 4; j++) {
      Matrix minor(3, 3);
      size_t k = 0;
      for (size_t r = 0; r < 4; r++)
        if (r != i)
          for (size_t s = 0; s < 4; s++)
            if (s != j) minor.a[k++] = m(r, s);
      auto v = minor.determinant();
      sum += v * v;
    }
  const auto w = walsh(p);
  auto pair = [&](size_t i, size_t j) { return w[bit(i) | bit(j)]; };
  auto x = w[15] - pair(a, b) * pair(c, d);
  auto y = pair(a, c) * pair(b, d) - pair(a, d) * pair(b, c);
  Q residual = x * x + y * y;
  for (unsigned m = 0; m < 16; m++)
    if (std::popcount(m) % 2) residual += w[m] * w[m];
  return {m.rank(), sum, residual};
}

inline std::optional<size_t> best_split(const Distribution& p) {
  std::optional<size_t> best;
  Q low;
  for (size_t k = 0; k < 3; k++) {
    auto q = score(k, p).sum_squared_minors;
    if (!k || q < low) {
      low = q;
      best = k;
    } else if (q == low)
      best.reset();
  }
  return best;
}

struct Support {
  std::array<size_t, 3> votes{};
  size_t tied = 0;
};
// Conditional binomial draws give a multinomial sample in 15 draws.
// Keep rare categories well above roundoff in the binomial sampler.
template <class Generator> Support bootstrap(const Counts& c, size_t replicates, Generator& rng) {
  if (replicates == 0) throw std::invalid_argument("no bootstrap replicates");
  uint64_t n = 0;
  for (auto x : c) {
    if (x > (uint64_t(1) << 31) - 1 - n) throw std::length_error("bootstrap count too large");
    n += x;
  }
  if (!n) throw std::invalid_argument("no observed patterns");
  Support out;
  for (size_t r = 0; r < replicates; r++) {
    Counts draw{};
    auto remaining = n, weight = n;
    for (size_t j = 0; j < 15 && remaining; j++) {
      if (!c[j]) continue;
      const auto small = std::min(c[j], weight - c[j]);
      const uint64_t k = small ? std::binomial_distribution<long long>(remaining, double(small) / weight)(rng) : 0;
      draw[j] = c[j] == small ? k : remaining - k;
      weight -= c[j];
      remaining -= draw[j];
    }
    draw[15] = remaining;
    auto best = best_split(frequencies(draw));
    if (best)
      out.votes[*best]++;
    else
      out.tied++;
  }
  return out;
}
} // namespace evolution::phylogeny::quartet
