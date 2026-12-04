// The engine of the linguistics domain (ADR 0215): a generative relational corpus with declared languages, behind one JSON
// request/response program (`api/cpp/science/linguistics.hpp`), driven from Python by `api/python/science/linguistics.py`.
// It reads only the files a request names (a holding to inspect).

#include "science/linguistics.hpp"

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
    reply.set("result", science::linguistics::answer(r));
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
    else if (std::strcmp(argv[i], "--data") == 0 && i + 1 < argc) ++i;  // the products' folder, which this engine does not read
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
