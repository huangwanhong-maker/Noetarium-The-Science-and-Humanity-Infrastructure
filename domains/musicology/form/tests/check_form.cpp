#include <calx/verification/check.hpp>
#include <musicology/form/form.hpp>

#include <cmath>
#include <vector>

int main() {
  using namespace musicology::form;
  calx::verification::Suite s;

  // 1. Exact formal section classification & palindrome/recapitulation symmetry
  s.require("Strophic AAA classified correctly", classify_form({"A", "A", "A"}) == FormClass::Strophic);
  s.require("Binary AB classified correctly", classify_form({"A", "B"}) == FormClass::Binary);
  s.require("Ternary ABA classified correctly", classify_form({"A", "B", "A"}) == FormClass::Ternary);
  s.require("5-part Rondo ABACA classified correctly", classify_form({"A", "B", "A", "C", "A"}) == FormClass::Rondo);
  s.require("7-part Rondo ABACABA classified correctly",
            classify_form({"A", "B", "A", "C", "A", "B", "A"}) == FormClass::Rondo);
  s.require("Arch ABCBA classified correctly & palindromic",
            classify_form({"A", "B", "C", "B", "A"}) == FormClass::Arch &&
                is_palindromic_form({"A", "B", "C", "B", "A"}));
  s.require("Through-composed ABCD classified correctly",
            classify_form({"A", "B", "C", "D"}) == FormClass::ThroughComposed);

  // 2. Exact Shannon structural entropy bounds
  s.check("Strophic entropy == 0 bits", section_entropy_bits({"A", "A", "A", "A"}), 1e-13);
  s.check("Uniform 4-section through-composed entropy == 2 bits",
          std::abs(section_entropy_bits({"A", "B", "C", "D"}) - 2.0), 1e-13);

  // 3. Cosine Self-Similarity Matrix symmetry/unit diagonal & Foote (2000) checkerboard boundary peak
  std::vector<std::vector<double>> frames;
  for (int i = 0; i < 6; ++i) frames.push_back({1.0, 0.0, 0.0});  // Section A (frames 0..5)
  for (int i = 0; i < 6; ++i) frames.push_back({0.0, 1.0, 0.0});  // Section B (frames 6..11)
  const auto S = cosine_self_similarity(frames);
  s.check("SSM unit diagonal S[0][0] == 1", std::abs(S[0][0] - 1.0), 1e-13);
  s.check("SSM symmetry S[2][8] == S[8][2]", std::abs(S[2][8] - S[8][2]), 1e-13);
  const auto nov = foote_novelty_curve(S, 3);
  s.check("Foote novelty == 0 inside constant Section A (k=3)", std::abs(nov[3]), 1e-13);
  s.check("Foote novelty peaks at exact boundary k=6 (nov == 0.5)", std::abs(nov[6] - 0.5), 1e-13);
  s.require("Boundary k=6 strictly exceeds all adjacent frames", nov[6] > nov[5] && nov[6] > nov[7]);

  // 4. Golden section proportion check
  s.check("Golden section climax at 61.8034 / 100 has near-zero deviation",
          std::abs(golden_section_deviation(61.8033988749895, 100.0)), 1e-10);

  return s.done();
}
