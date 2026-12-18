#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>

namespace geography::remote_sensing {

// Blue, green, red, narrow NIR, SWIR-1, SWIR-2. One co-registered ground footprint.
using Spectrum = std::array<double, 6>;
using DigitalNumbers = std::array<std::uint16_t, 6>;
inline constexpr double missing = std::numeric_limits<double>::quiet_NaN();

enum class Mask : std::uint16_t {
  fill = 1,
  saturated = 2,
  cloud = 4,
  adjacent = 8,
  cirrus = 16,
  shadow = 32,
  snow = 64,
  terrain = 128,
  aerosol = 256,
  range = 512,
  uncertain = 1024
};

struct Pixel {
  Spectrum reflectance{missing, missing, missing, missing, missing, missing};
  std::uint16_t flags = 0;
  bool water_hint = false; // Ancillary QA label. Allowed through the optical screen.

  bool has(Mask bit) const { return (flags & static_cast<std::uint16_t>(bit)) != 0; }
  void flag(Mask bit) { flags |= static_cast<std::uint16_t>(bit); }
  bool clear() const {
    return flags == 0 && std::all_of(reflectance.begin(), reflectance.end(), [](double x) { return x >= 0 && x <= 1; });
  }
};

namespace detail {
inline void check_range(Pixel& p) {
  for (double x : p.reflectance)
    if (!(x >= 0 && x <= 1)) p.flag(Mask::range);
}
} // namespace detail

// Collection 2 Level-2 SR_B2 through SR_B7. An absent SR_QA_AEROSOL skips that test.
inline Pixel landsat89(const DigitalNumbers& dn, std::uint16_t qa_pixel, std::uint16_t qa_radsat,
                       std::optional<std::uint8_t> sr_qa_aerosol = std::nullopt) {
  Pixel p{};
  for (std::size_t i = 0; i < 6; ++i) {
    if (dn[i] == 0) p.flag(Mask::fill);
    p.reflectance[i] = dn[i] * 0.0000275 - 0.2;
  }
  detail::check_range(p);
  if (qa_pixel & 1) p.flag(Mask::fill);
  if (qa_pixel & 2) p.flag(Mask::adjacent);
  if ((qa_pixel & 4) || ((qa_pixel >> 14) & 3) == 3) p.flag(Mask::cirrus);
  if ((qa_pixel & 8) || ((qa_pixel >> 8) & 3) >= 2) p.flag(Mask::cloud);
  if ((qa_pixel & 16) || ((qa_pixel >> 10) & 3) == 3) p.flag(Mask::shadow);
  if ((qa_pixel & 32) || ((qa_pixel >> 12) & 3) == 3) p.flag(Mask::snow);
  for (int shift : {10, 12, 14})
    if (((qa_pixel >> shift) & 3) == 2) p.flag(Mask::uncertain);
  p.water_hint = (qa_pixel & 128) != 0;
  if (qa_radsat & 0x7e) p.flag(Mask::saturated);
  if (qa_radsat & (1 << 11)) p.flag(Mask::terrain);
  if (sr_qa_aerosol) {
    if (*sr_qa_aerosol & 1) p.flag(Mask::fill);
    if ((*sr_qa_aerosol >> 6) == 3) p.flag(Mask::aerosol);
  }
  return p;
}

// Sentinel-2 L2A B02 B03 B04 B8A B11 B12. Supply offsets in DN, e.g. -1000 for native
// data where specified in metadata, zero if already shifted. DN=0 is reserved for no data.
inline Pixel sentinel2(const DigitalNumbers& dn, std::uint8_t scl, const Spectrum& boa_add_offset_dn,
                       double quantification = 10000) {
  if (!(quantification > 0 && std::isfinite(quantification))) throw std::invalid_argument("invalid BOA quantification");
  Pixel p{};
  for (std::size_t i = 0; i < 6; ++i) {
    if (!std::isfinite(boa_add_offset_dn[i])) throw std::invalid_argument("invalid BOA offset");
    if (dn[i] == 0) p.flag(Mask::fill);
    p.reflectance[i] = (dn[i] + boa_add_offset_dn[i]) / quantification;
  }
  detail::check_range(p);
  switch (scl) {
  case 0:
    p.flag(Mask::fill);
    break;
  case 1:
    p.flag(Mask::saturated);
    break;
  case 2:
    p.flag(Mask::terrain);
    break;
  case 3:
    p.flag(Mask::shadow);
    break;
  case 4:
  case 5:
    break;
  case 6:
    p.water_hint = true;
    break;
  case 7:
    p.flag(Mask::uncertain);
    break;
  case 8:
  case 9:
    p.flag(Mask::cloud);
    break;
  case 10:
    p.flag(Mask::cirrus);
    break;
  case 11:
    p.flag(Mask::snow);
    break;
  default:
    throw std::invalid_argument("unknown Sentinel-2 SCL code");
  }
  return p;
}

// NASA HLS v2.0 L30 B02..07 or S30 B02 B03 B04 B8A B11 B12. Bit 0 is reserved in v2.
inline Pixel hls(const std::array<std::int16_t, 6>& dn, std::uint8_t fmask) {
  Pixel p{};
  for (std::size_t i = 0; i < 6; ++i) {
    if (dn[i] == -9999) p.flag(Mask::fill);
    p.reflectance[i] = dn[i] * 0.0001;
  }
  detail::check_range(p);
  if (fmask == 255) {
    p.flag(Mask::fill);
    return p;
  }
  if (fmask & 2) p.flag(Mask::cloud);
  if (fmask & 4) p.flag(Mask::adjacent);
  if (fmask & 8) p.flag(Mask::shadow);
  if (fmask & 16) p.flag(Mask::snow);
  p.water_hint = (fmask & 32) != 0;
  if ((fmask >> 6) == 3) p.flag(Mask::aerosol);
  return p;
}

struct Indices {
  double ndvi = missing, evi = missing, ndmi = missing, nbr = missing, ndwi = missing, mndwi = missing;
};

// All ratios use calibrated reflectance. Suppress each unstable denominator independently.
// NDWI uses green and NIR (McFeeters), NDMI uses NIR and SWIR-1.
inline Indices indices(const Pixel& p, double denominator_floor = 1.e-6) {
  if (!std::isfinite(denominator_floor) || denominator_floor < 0) throw std::invalid_argument("invalid denominator floor");
  if (!p.clear()) return {};
  const auto [blue, green, red, nir, swir1, swir2] = p.reflectance;
  auto ratio = [&](double a, double b) { return b > denominator_floor ? a / b : missing; };
  auto difference = [&](double a, double b) { return ratio(a - b, a + b); };
  return {difference(nir, red),   ratio(2.5 * (nir - red), 1 + nir + 6 * red - 7.5 * blue),
          difference(nir, swir1), difference(nir, swir2),
          difference(green, nir), difference(green, swir1)};
}

struct AreaSummary {
  double total_area, valid_area;
  double coverage, observed_mean;
  double above_area_lower, above_area_upper;
};

// Each footprint occurs once. NaN is unobserved. The exceedance bounds assign every
// unobserved cell first below or equal to the threshold, then strictly above it.
inline AreaSummary summarize_area(std::span<const double> values, std::span<const double> area, double threshold) {
  if (values.empty() || values.size() != area.size() || !std::isfinite(threshold))
    throw std::invalid_argument("invalid area inputs");
  long double valid = 0, unknown = 0, weighted = 0, above = 0;
  for (std::size_t i = 0; i < area.size(); ++i) {
    const long double a = area[i];
    if (!std::isfinite(a) || a <= 0 || std::isinf(values[i])) throw std::invalid_argument("invalid area or optical index");
    if (std::isnan(values[i])) {
      unknown += a;
      continue;
    }
    valid += a;
    weighted += values[i] * a;
    if (values[i] > threshold) above += a;
  }
  const long double total = valid + unknown;
  if (total > std::numeric_limits<double>::max() || !std::isfinite(weighted))
    throw std::overflow_error("area summary overflow");
  return {double(total), double(valid),          double(valid / total), valid ? double(weighted / valid) : missing,
          double(above), double(above + unknown)};
}
} // namespace geography::remote_sensing
