// The physical-computing engine for the probabilistic family (ADR 0223): its simulators run as experiments (science/physical_computing/probabilistic.hpp), and their energy booked.
// One JSON request a line ({"op": …}; science/physical_computing.hpp), driven from Python by
// api/python/science/physical_computing.py. It reads no file: profiles come whole in the request.

#include "science/physical_computing.hpp"
#include "science/program.hpp"
#include "science/physical_computing/probabilistic.hpp"

int main(int argc, char** argv) {
  science::physical_computing::Catalogue catalogue;
  science::physical_computing::add_probabilistic(catalogue);
  return science::program::run(argc, argv, [&](const science::Json& r) { return science::physical_computing::answer(r, catalogue); });
}
