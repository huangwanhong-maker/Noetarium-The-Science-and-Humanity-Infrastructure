#pragma once
#include <cmath>
#include <stdexcept>
namespace ecology::forest::dynamics {
namespace detail {
inline void nonnegative(double x) {
  if (!(x >= 0 && std::isfinite(x))) throw std::invalid_argument("forest dynamics requires a finite nonnegative value");
}
inline void positive(double x) {
  if (!(x > 0 && std::isfinite(x))) throw std::invalid_argument("forest dynamics requires a finite positive value");
}
inline void fraction(double x) {
  if (!(x >= 0 && x <= 1)) throw std::invalid_argument("forest dynamics fraction outside [0,1]");
}
inline double finite(double x) {
  if (!std::isfinite(x)) throw std::overflow_error("forest dynamics numerical range exceeded");
  return x;
}
} // namespace detail
} // namespace ecology::forest::dynamics
