// Compiled C++20 engine for GIS-integrated urban generative-relational history corpora (ADR 0214).
// Serves JSON requests line-by-line or one-shot via science::program::run.

#include "science/program.hpp"
#include "science/urban_history_corpus.hpp"

int main(int argc, char** argv) {
  return science::program::run(argc, argv, science::urban_history_corpus::answer);
}
