// Canonical typed runtime state tags for discrete-event scheduling.
//
// Tags carry extensible domain-specific state (such as sequence-dependent machine setups, crew shift counters,
// or recent-activity flags) in a deterministic sorted map so exact dynamic programming can project and compare
// non-monotone state attributes without hardcoding domain fields into the scheduling core.

#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <variant>

namespace optimization::event_scheduling {

using TagValue = std::variant<std::monostate, std::int64_t, double, bool, std::string>;
using TagMap = std::map<std::string, TagValue>;

inline bool tag_is_none(const TagValue& v) noexcept {
  return std::holds_alternative<std::monostate>(v);
}

inline std::optional<std::int64_t> tag_as_int(const TagValue& v) noexcept {
  if (const auto* p = std::get_if<std::int64_t>(&v)) return *p;
  return std::nullopt;
}

inline std::optional<double> tag_as_double(const TagValue& v) noexcept {
  if (const auto* p = std::get_if<double>(&v)) return *p;
  if (const auto* p = std::get_if<std::int64_t>(&v)) return static_cast<double>(*p);
  return std::nullopt;
}

inline std::optional<bool> tag_as_bool(const TagValue& v) noexcept {
  if (const auto* p = std::get_if<bool>(&v)) return *p;
  return std::nullopt;
}

inline std::optional<std::string> tag_as_string(const TagValue& v) {
  if (const auto* p = std::get_if<std::string>(&v)) return *p;
  return std::nullopt;
}

}  // namespace optimization::event_scheduling
