// What the study's programs share: words written to and read from a line of text, a file of readings streamed in order with the
// work on each line done on every core, and a little JSON.

#pragma once

#include <molecular_science/syntax/words.hpp>
#include <syntaxis/stacked/grammar.hpp>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace study {

using syntaxis::stacked::Word;

inline std::uint64_t fnv(const std::string& s) {
  std::uint64_t h = 1469598103934665603ull;
  for (unsigned char c : s) h = (h ^ c) * 1099511628211ull;
  return h;
}

inline std::vector<std::string> split(const std::string& line, char by = '\t') {
  std::vector<std::string> out;
  std::size_t from = 0;
  while (true) {
    const auto to = line.find(by, from);
    out.push_back(line.substr(from, to == std::string::npos ? std::string::npos : to - from));
    if (to == std::string::npos) break;
    from = to + 1;
  }
  return out;
}

// A word on one line: its labels by spaces, then "|", then its cones by spaces, each "base,base/edge,edge" ("~" a virtual edge).
inline std::string written(const Word& W) {
  std::string s;
  for (std::size_t i = 0; i < W.vertex.size(); i++) s += (i ? " " : "") + W.vertex[i];
  s += "|";
  for (std::size_t i = 1; i < W.cone.size(); i++) {
    if (i > 1) s += " ";
    for (std::size_t k = 0; k < W.cone[i].base.size(); k++) s += (k ? "," : "") + std::to_string(W.cone[i].base[k]);
    s += "/";
    for (std::size_t k = 0; k < W.cone[i].edge.size(); k++) s += (k ? "," : "") + (W.cone[i].edge[k].empty() ? std::string("~") : W.cone[i].edge[k]);
  }
  return s;
}
inline Word word(const std::string& text) {
  Word W;
  const auto bar = text.find('|');
  W.vertex = split(text.substr(0, bar), ' ');
  W.cone.resize(W.vertex.size());
  if (W.vertex.size() > 1) {
    const auto cones = split(text.substr(bar + 1), ' ');
    for (std::size_t i = 0; i < cones.size(); i++) {
      const auto slash = cones[i].find('/');
      for (const auto& b : split(cones[i].substr(0, slash), ',')) W.cone[i + 1].base.push_back(std::stoul(b));
      for (const auto& e : split(cones[i].substr(slash + 1), ',')) W.cone[i + 1].edge.push_back(e == "~" ? std::string() : e);
    }
  }
  return W;
}

inline unsigned cores() { return std::max(1u, std::thread::hardware_concurrency()); }

// fn(thread, i) for i < n, on every core.
inline void parallel(std::size_t n, const std::function<void(unsigned, std::size_t)>& fn, std::size_t chunk = 64) {
  const unsigned T = std::min<std::size_t>(cores(), std::max<std::size_t>(1, n));
  std::atomic<std::size_t> next{0};
  std::vector<std::thread> threads;
  for (unsigned t = 0; t < T; t++)
    threads.emplace_back([&, t] {
      while (true) {
        const std::size_t from = next.fetch_add(chunk);
        if (from >= n) return;
        for (std::size_t i = from; i < std::min(n, from + chunk); i++) fn(t, i);
      }
    });
  for (auto& t : threads) t.join();
}

// A line of a file of readings (made by `study read`).
struct Entry {
  std::string id, part, status;
  std::size_t atoms = 0, bonds = 0, treewidth = 0, greedy = 0;
  std::uint64_t key = 0;
  bool canonical = true;
  std::string text;  // the word, as written
};
inline Entry entry(const std::string& line) {
  const auto c = split(line);
  Entry e;
  e.id = c.at(0), e.part = c.at(1), e.atoms = std::stoul(c.at(2)), e.bonds = std::stoul(c.at(3)), e.key = std::stoull(c.at(4), nullptr, 16);
  e.treewidth = std::stoul(c.at(5)), e.greedy = std::stoul(c.at(6)), e.canonical = c.at(7) == "1", e.status = c.at(8), e.text = c.size() > 9 ? c[9] : "";
  return e;
}

// "path:part" (part empty or "all": every part). The entries that read (status ok) of a part, at most `limit` (0: all), each made
// into a T on every core and used in the file's order.
struct Source {
  std::string path, part;
};
inline Source source(const std::string& spec) {
  const auto colon = spec.rfind(':');
  if (colon == std::string::npos) return {spec, ""};
  return {spec.substr(0, colon), spec.substr(colon + 1) == "all" ? "" : spec.substr(colon + 1)};
}
template <class T>
std::size_t stream(const Source& from, std::size_t limit, const std::function<T(unsigned, const Entry&)>& make, const std::function<void(const Entry&, T&)>& use) {
  std::ifstream in(from.path);
  if (!in) throw std::runtime_error("cannot open " + from.path);
  std::string line;
  std::size_t taken = 0;
  bool more = true;
  while (more) {
    std::vector<Entry> batch;
    while (batch.size() < 8192 && (more = static_cast<bool>(std::getline(in, line)))) {
      if (line.empty() || line[0] == '#') continue;
      Entry e = entry(line);
      if (e.status != "ok" || (!from.part.empty() && e.part != from.part)) continue;
      batch.push_back(std::move(e));
      if (limit && taken + batch.size() >= limit) {
        more = false;
        break;
      }
    }
    std::vector<T> made(batch.size());
    parallel(batch.size(), [&](unsigned t, std::size_t i) { made[i] = make(t, batch[i]); });
    for (std::size_t i = 0; i < batch.size(); i++) use(batch[i], made[i]);
    taken += batch.size();
  }
  return taken;
}

inline std::string quoted(const std::string& s) {
  std::string out = "\"";
  for (char c : s) {
    if (c == '"' || c == '\\') out += '\\';
    out += c;
  }
  return out + "\"";
}
inline std::string num(double x) {
  char buffer[64];
  std::snprintf(buffer, sizeof buffer, "%.10g", x);
  return buffer;
}

}  // namespace study
