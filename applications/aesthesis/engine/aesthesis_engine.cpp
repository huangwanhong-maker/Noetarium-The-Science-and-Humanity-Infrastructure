// Native C++20 JSON-RPC line-protocol engine for Aesthesis (ADR 0283).
// Reads one JSON request per line on stdin and writes one JSON response per line on stdout (persistent worker mode),
// or processes a single JSON argument when passed `--once '<json>'`.

#include <science/aesthesis.hpp>

#include <iostream>
#include <string>

int main(int argc, char** argv) {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);

  auto dispatch = [](const std::string& line) -> std::string {
    try {
      const science::Json req = science::Json::parse(line);
      const science::Json ans = science::aesthesis::answer(req);
      return science::Json::object({{"ok", true}, {"result", ans}}).dump();
    } catch (const std::exception& e) {
      return science::Json::object({{"ok", false}, {"error", std::string(e.what())}}).dump();
    }
  };

  if (argc >= 3 && std::string(argv[1]) == "--once") {
    std::cout << dispatch(argv[2]) << '\n' << std::flush;
    return 0;
  }

  std::string line;
  while (std::getline(std::cin, line)) {
    if (line.empty()) continue;
    std::cout << dispatch(line) << '\n' << std::flush;
  }
  return 0;
}
