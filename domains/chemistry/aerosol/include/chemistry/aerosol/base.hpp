#pragma once

#include <physis/units/constants.hpp>

#include <cmath>
#include <stdexcept>

namespace chemistry::aerosol {

inline constexpr double R = physis::units::si::avogadro * physis::units::si::boltzmann;

namespace detail {
inline double positive(double x, const char* what) {
  if (!(x > 0 && std::isfinite(x))) throw std::invalid_argument(what);
  return x;
}
inline double nonnegative(double x, const char* what) {
  if (!(x >= 0 && std::isfinite(x))) throw std::invalid_argument(what);
  return x;
}
inline double checked(double x) {
  if (!std::isfinite(x)) throw std::overflow_error("nonfinite aerosol calculation");
  return x;
}
inline double nonzero(double x) {
  if (!(checked(x) > 0)) throw std::underflow_error("aerosol calculation below resolution");
  return x;
}
} // namespace detail
} // namespace chemistry::aerosol
