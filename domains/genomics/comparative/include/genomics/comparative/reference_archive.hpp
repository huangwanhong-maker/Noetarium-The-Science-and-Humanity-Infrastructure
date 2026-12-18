// Layout statistics for public chromosome-size tables. No base calls are needed.
#pragma once
#include <algorithm>
#include <charconv>
#include <cstdint>
#include <istream>
#include <limits>
#include <map>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace genomics::comparative {
using Length = std::uint64_t;
struct Continuity {
  Length nx;
  size_t lx;
  bool operator==(const Continuity&) const = default;
};
struct LayoutChange {
  std::vector<std::string> added, removed, resized, unchanged;
};
class ReferenceLayout {
  std::string release_;
  std::map<std::string, Length> lengths_;
  std::vector<Length> descending_;
  Length total_ = 0;

public:
  ReferenceLayout(std::string release, std::map<std::string, Length> entries)
      : release_(std::move(release)), lengths_(std::move(entries)) {
    if (release_.empty() || lengths_.empty()) throw std::invalid_argument("empty reference release");
    for (auto& [name, n] : lengths_) {
      if (!n || name.empty()) throw std::invalid_argument("empty reference record");
      if (n > std::numeric_limits<Length>::max() - total_) throw std::overflow_error("total coordinate span");
      total_ += n;
      descending_.push_back(n);
    }
    std::sort(descending_.rbegin(), descending_.rend());
  }
  static ReferenceLayout read(std::string release, std::istream& input) {
    std::map<std::string, Length> entries;
    std::string line;
    size_t row = 0;
    while (std::getline(input, line)) {
      ++row;
      std::istringstream fields(line);
      std::string name, token, extra;
      if (!(fields >> name) || name.starts_with('#')) continue;
      auto fail = [&]() { return std::invalid_argument("invalid reference row " + std::to_string(row)); };
      if (!(fields >> token) || (fields >> extra)) throw fail();
      Length n = 0;
      auto end = token.data() + token.size();
      auto [ptr, err] = std::from_chars(token.data(), end, n);
      if (err != std::errc() || ptr != end || !n || !entries.emplace(name, n).second) throw fail();
    }
    if (input.bad() || !input.eof()) throw std::runtime_error("incomplete reference table");
    return ReferenceLayout(std::move(release), std::move(entries));
  }
  const std::string& release() const { return release_; }
  const auto& records() const { return lengths_; }
  Length span() const { return total_; }
  // A separate denominator gives NGx and LGx. An unattained threshold is missing.
  std::optional<Continuity> continuity(unsigned percent = 50, std::optional<Length> reference = std::nullopt) const {
    Length n = reference.value_or(total_);
    if (!percent || percent > 100 || !n) throw std::invalid_argument("percent must be 1..100 and denominator positive");
    Length threshold = n / 100 * percent + ((n % 100) * percent + 99) / 100;
    if (threshold > total_) return std::nullopt;
    size_t k = 0;
    Length sum = 0;
    do {
      sum += descending_[k++];
    } while (sum < threshold);
    return Continuity{descending_[k - 1], k};
  }
  // Area under the length-weighted survival curve.
  long double au_n() const {
    long double squares = 0;
    for (auto n : descending_)
      squares += static_cast<long double>(n) * n;
    return squares / total_;
  }
  long double effective_count() const { return total_ / au_n(); }
  ReferenceLayout select(const std::vector<std::string>& names) const {
    std::map<std::string, Length> subset;
    for (auto& key : names)
      if (!subset.emplace(key, lengths_.at(key)).second) throw std::invalid_argument("duplicate selection");
    return ReferenceLayout(release_, std::move(subset));
  }
  LayoutChange compare(const ReferenceLayout& newer) const {
    LayoutChange delta;
    for (const auto& [key, length] : lengths_) {
      auto it = newer.lengths_.find(key);
      if (it == newer.lengths_.end())
        delta.removed.push_back(key);
      else
        (it->second == length ? delta.unchanged : delta.resized).push_back(key);
    }
    for (const auto& [key, length] : newer.lengths_)
      if (!lengths_.contains(key)) delta.added.push_back(key);
    return delta;
  }
};
} // namespace genomics::comparative
