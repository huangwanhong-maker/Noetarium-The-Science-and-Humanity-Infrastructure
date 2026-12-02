// Compiled JSON Engine for Criticality-Driven Multi-Objective Urban Water
// Emergency Planning and Hybrid Infrastructure Optimization (ADR 0203):
// wraps `api/cpp/science/urban_water_opt.hpp` (composing
// `heuresis::multiobjective::{Nsga3, Moead, Nsga2}`,
// `heuresis::diversity::MapElites`, `civil_engineering::water`,
// `climate::adaptation`, and `risk_management::{financing, wellbeing, criticality}`),
// driven from Python by `api/python/science/urban_water_opt.py`.
//
// Answers one JSON request on stdin (or CLI argument) with one JSON line
// `{"ok": true, "result": ...}` or `{"ok": false, "error": ...}`;
// with `--serve`, answers one JSON request per line until EOF.

#include "science/urban_water_opt.hpp"

#include <cstring>
#include <exception>
#include <iostream>
#include <iterator>
#include <string>

namespace {

using science::Json;

std::string respond(const std::string& line) {
  Json reply = Json::object();
  bool has_id = false;
  Json req_id;
  try {
    const Json r = Json::parse(line);
    if (r.has("id")) {
      has_id = true;
      req_id = r["id"];
      reply.set("id", req_id);
    }
    reply.set("ok", Json(true));
    reply.set("result", science::urban_water_opt::answer(r));
  } catch (const std::exception& e) {
    reply = Json::object();
    if (has_id) reply.set("id", req_id);
    reply.set("ok", Json(false));
    reply.set("error", Json(std::string(e.what())));
  }
  return reply.dump();
}

}  // namespace

int main(int argc, char** argv) {
  std::ios::sync_with_stdio(false);
  bool serve = false;
  std::string request;
  for (int i = 1; i < argc; ++i) {
    if (std::strcmp(argv[i], "--serve") == 0) {
      serve = true;
    } else if (std::strcmp(argv[i], "--data") == 0 && i + 1 < argc) {
      ++i;
    } else {
      request = argv[i];
    }
  }
  if (serve) {
    std::string line;
    while (std::getline(std::cin, line)) {
      if (!line.empty()) std::cout << respond(line) << "\n" << std::flush;
    }
    return 0;
  }
  if (request.empty()) {
    request.assign(std::istreambuf_iterator<char>(std::cin), std::istreambuf_iterator<char>());
  }
  std::cout << respond(request) << "\n";
  return 0;
}
