// Reads the proposed humanist architecture (humanist.arch, in this folder) and the standard architecture of kybernesis, and
// answers with the foundation's own checks: every constraint and categorical claim of the proposal (architecture/checks.hpp),
// and the revision from the standard to the proposal (architecture/revision.hpp). Prints one line per check, the revision's
// difference in words, and a last line "admitted: yes" or "admitted: no". It writes nothing but its standard output.
//
//   check_humanist <standard.arch> <humanist.arch>

#include <kybernesis/architecture/checks.hpp>
#include <kybernesis/architecture/language.hpp>
#include <kybernesis/architecture/revision.hpp>

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

using namespace kybernesis::architecture;

namespace {

std::string slurp(const std::string& path) {
  std::ifstream in(path);
  std::stringstream s;
  s << in.rdbuf();
  return s.str();
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 3) {
    std::cerr << "usage: check_humanist <standard.arch> <humanist.arch>\n";
    return 2;
  }
  const Reading standard = read(slurp(argv[1]));
  const Reading proposal = read(slurp(argv[2]));
  if (!standard.ok() || !proposal.ok()) {
    const auto& faults = standard.ok() ? proposal.faults : standard.faults;
    std::cout << "read: fault at line " << (faults.empty() ? 0 : faults[0].line) << ": " << (faults.empty() ? "" : faults[0].message) << "\n";
    std::cout << "admitted: no\n";
    return 1;
  }
  const Architecture& a = proposal.architecture;
  std::size_t next = 0, boundaries = 0;
  for (const auto& w : a.wires) next += w.next;
  for (const auto& b : a.blocks) boundaries += b.boundary;
  std::cout << "declaration: " << a.name << " version " << a.version << "; " << a.kinds.size() << " kinds, " << a.types.size() << " types, "
            << a.blocks.size() << " blocks (" << boundaries << " boundaries), " << a.wires.size() << " wires (" << next << " to the next turn)\n";
  const Verification v = verify(a);
  std::size_t constraints = 0, categorical = 0, held = 0;
  for (const auto& c : v.checks) {
    constraints += c.kind == "constraint";
    categorical += c.kind == "category";
    held += c.verdict.holds();
    std::cout << "check [" << c.kind << "] " << c.name << ": " << kybernesis::kernel::word(c.verdict.status)
              << (c.verdict.reason.empty() ? "" : " (" + c.verdict.reason + ")") << "\n";
  }
  std::cout << "constraints: " << constraints << "\ncategorical: " << categorical << "\nheld: " << held << " of " << v.checks.size() << "\n";
  const Revision rev = revise(standard.architecture, a);
  std::cout << "revision: " << kybernesis::kernel::word(rev.verdict.status) << (rev.verdict.reason.empty() ? "" : " (" + rev.verdict.reason + ")") << "\n";
  std::cout << "difference: " << words(rev.difference) << "\n";
  std::cout << "blocks added: " << rev.difference.blocks_added.size() << "\nwires added: " << rev.difference.wires_added.size()
            << "\nwires removed: " << rev.difference.wires_removed.size() << "\n";
  const bool admitted = v.admitted() && rev.verdict.holds();
  std::cout << "admitted: " << (admitted ? "yes" : "no") << "\n";
  return admitted ? 0 : 1;
}
