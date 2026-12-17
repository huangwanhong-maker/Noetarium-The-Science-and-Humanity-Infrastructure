#pragma once

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

namespace reference_survey {
inline std::ifstream fixture(const std::string& file) {
#ifdef LSS_FIXTURES
  const std::filesystem::path root = LSS_FIXTURES;
#else
  const auto root = std::filesystem::path(__FILE__).parent_path() / "fixtures";
#endif
  std::ifstream input(root / file);
  if (!input) throw std::runtime_error("missing fixture " + file);
  return input;
}
}  // namespace reference_survey
