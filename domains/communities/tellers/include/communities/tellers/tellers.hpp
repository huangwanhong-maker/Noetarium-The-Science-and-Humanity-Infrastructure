// Tellers: functions from the ballots of a record to a tally, one for each named method of deciding.
//
// A decision may be attested by an office (thesmos's decision 0019): its ballots are of any form, kept as written, and the office's
// holder attests the outcome with a tally by a named method. The ground counts nothing. A teller recounts: it reads the ballots from the
// record and gives the tally of its method, so that anyone may hold an attestation to the ballots it rests on. A new method of deciding
// is a new teller here and a name in a charter; nothing of the ground changes.
//
// The methods kept, on nomos's social choice:
//
//   plurality        a ballot names one option; the option named most often wins
//   approval         a ballot lists the options approved, separated by commas; the option approved most often wins
//   borda            a ballot ranks options, best first, separated by ">"; an option scores the options below it, the unranked sharing
//                    what remains (nomos's borda)
//   instant runoff   a ballot ranks options; the option with fewest first preferences is eliminated until one holds a majority of the
//                    ballots still counted
//   condorcet        a ballot ranks options; the option that beats every other in pairwise comparison wins, and there may be none
//
// Options are the labels the ballots name, trimmed of spaces, in the order of their names. A ballot that names nothing, or names an
// option twice, is spoiled and counted in no method. Ties are reported as several winners, never broken silently.

#pragma once

#include <nomos/choice/condorcet.hpp>
#include <nomos/choice/profile.hpp>
#include <nomos/choice/scoring.hpp>

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace communities::tellers {

struct Tally {
  bool ok = false;
  std::string method, reason;
  std::vector<std::string> options;  // in the order of their names
  std::vector<double> scores;        // by the method's own count; for an instant runoff, the last round; for condorcet, pairwise wins
  std::vector<std::string> winners;  // several on a tie, none where the method finds none
  std::vector<std::string> spoiled;  // the voters whose ballots do not read
  long long counted = 0;
  std::string text;                  // the tally in words
};

inline const std::set<std::string>& methods() {
  static const std::set<std::string> m = {"plurality", "approval", "borda", "instant runoff", "condorcet"};
  return m;
}

namespace detail {
inline std::string trimmed(const std::string& s) {
  const auto a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
  return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}
inline std::vector<std::string> split(const std::string& s, char by) {
  std::vector<std::string> out;
  std::size_t at = 0;
  while (at <= s.size()) {
    const auto next = s.find(by, at);
    out.push_back(trimmed(s.substr(at, next == std::string::npos ? std::string::npos : next - at)));
    if (next == std::string::npos) break;
    at = next + 1;
  }
  return out;
}
inline std::string number(double x) {
  if (x == static_cast<double>(static_cast<long long>(x))) return std::to_string(static_cast<long long>(x));
  std::string s = std::to_string(x);
  while (!s.empty() && s.back() == '0') s.pop_back();
  return s;
}
}  // namespace detail

// The tally of the ballots (voter to ballot as written) by a method.
inline Tally tell(const std::string& method, const std::map<std::string, std::string>& ballots) {
  Tally t;
  t.method = method;
  if (!methods().count(method)) {
    t.reason = "no teller counts by the method " + method;
    return t;
  }
  const char separator = method == "approval" ? ',' : '>';
  std::map<std::string, std::vector<std::string>> read;
  std::set<std::string> options;
  for (const auto& [voter, ballot] : ballots) {
    std::vector<std::string> named = method == "plurality" ? std::vector<std::string>{detail::trimmed(ballot)} : detail::split(ballot, separator);
    std::set<std::string> once(named.begin(), named.end());
    if (named.empty() || once.size() != named.size() || once.count(std::string())) {
      t.spoiled.push_back(voter);
      continue;
    }
    for (const auto& o : named) options.insert(o);
    read[voter] = std::move(named);
  }
  t.options.assign(options.begin(), options.end());
  t.counted = static_cast<long long>(read.size());
  t.ok = true;
  if (t.options.empty()) {
    t.text = "no ballot was counted";
    return t;
  }
  std::map<std::string, std::size_t> index;
  for (std::size_t k = 0; k < t.options.size(); k++) index[t.options[k]] = k;
  nomos::choice::Profile profile;
  profile.candidates = t.options.size();
  std::vector<std::vector<std::size_t>> approved;
  for (const auto& [voter, named] : read) {
    nomos::choice::Ballot b;
    for (const auto& o : named) b.ranking.push_back(index.at(o));
    approved.push_back(b.ranking);
    profile.ballots.push_back(std::move(b));
  }
  auto leaders = [&](const std::vector<double>& scores) {
    for (std::size_t w : nomos::choice::winners(scores)) t.winners.push_back(t.options[w]);
  };
  if (method == "plurality") t.scores = nomos::choice::plurality(profile), leaders(t.scores);
  else if (method == "approval") t.scores = nomos::choice::approval(profile.candidates, approved), leaders(t.scores);
  else if (method == "borda") t.scores = nomos::choice::borda(profile), leaders(t.scores);
  else if (method == "instant runoff") {
    const auto r = nomos::choice::instant_runoff(profile);
    t.scores = r.rounds.empty() ? std::vector<double>(profile.candidates, 0.0) : r.rounds.back();
    if (r.tie_broken) leaders(t.scores), t.reason = "a tie for elimination was met: the options that lead the last round are given";
    else t.winners.push_back(t.options[r.winner]);
  } else {
    const auto d = nomos::choice::pairwise(profile);
    t.scores = nomos::choice::copeland(d);
    if (const auto w = nomos::choice::condorcet_winner(d)) t.winners.push_back(t.options[*w]);
    else t.reason = "no option beats every other";
  }
  for (std::size_t k = 0; k < t.options.size(); k++) t.text += (k ? ", " : "") + t.options[k] + ": " + detail::number(t.scores[k]);
  t.text = method + " of " + std::to_string(t.counted) + (t.counted == 1 ? " ballot" : " ballots") + " (" + t.text + ")";
  if (t.winners.size() == 1) t.text += "; " + t.winners.front() + " wins";
  else if (t.winners.empty()) t.text += "; no option wins";
  else {
    std::string tied;
    for (const auto& w : t.winners) tied += (tied.empty() ? "" : ", ") + w;
    t.text += "; a tie among " + tied;
  }
  if (!t.spoiled.empty()) t.text += "; " + std::to_string(t.spoiled.size()) + " spoiled";
  return t;
}

}  // namespace communities::tellers
