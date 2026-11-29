// The engine of international treaty interpretation and legislative drafting impact analysis (ADR 0185):
// composes domains/legislation (`treaties`, `drafting`), domains/law, domains/policy, and foundations/hermeneia
// behind one JSON request/response program (`api/cpp/science/legislation.hpp`), driven from Python by
// `api/python/science/legislation.py`.

#include "science/legislation.hpp"

#include <cstring>
#include <exception>
#include <iostream>
#include <iterator>
#include <string>

namespace {

using science::Json;

std::string respond(const std::string& line) {
  Json reply = Json::object();
  try {
    const Json r = Json::parse(line);
    if (r.has("id")) reply.set("id", r["id"]);
    reply.set("ok", Json(true));
    reply.set("result", science::legislation_api::answer(r));
  } catch (const std::exception& e) {
    reply = Json::object({{"ok", Json(false)}, {"error", Json(std::string(e.what()))}});
  }
  return reply.dump();
}

}  // namespace

int main(int argc, char** argv) {
  std::ios::sync_with_stdio(false);
  bool serve = false;
  std::string request;
  for (int i = 1; i < argc; i++) {
    if (std::strcmp(argv[i], "--serve") == 0) serve = true;
    else if (std::strcmp(argv[i], "--data") == 0 && i + 1 < argc) ++i;
    else request = argv[i];
  }
  if (serve) {
    std::string line;
    while (std::getline(std::cin, line))
      if (!line.empty()) std::cout << respond(line) << "\n" << std::flush;
    return 0;
  }
  if (request.empty()) request.assign(std::istreambuf_iterator<char>(std::cin), std::istreambuf_iterator<char>());
  std::cout << respond(request) << "\n";
  return 0;
}
