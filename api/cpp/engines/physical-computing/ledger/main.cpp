// The physical-computing engine for the energy account alone (ADR 0223): accounts, floors and the vocabulary of profiles, with no simulator, so that it builds in seconds.
// One JSON request a line ({"op": …}; science/physical_computing.hpp), driven from Python by
// api/python/science/physical_computing.py. It reads no file: profiles come whole in the request.

#include "science/physical_computing.hpp"
#include "science/program.hpp"

int main(int argc, char** argv) {
  science::physical_computing::Catalogue catalogue;
  return science::program::run(argc, argv, [&](const science::Json& r) { return science::physical_computing::answer(r, catalogue); });
}
