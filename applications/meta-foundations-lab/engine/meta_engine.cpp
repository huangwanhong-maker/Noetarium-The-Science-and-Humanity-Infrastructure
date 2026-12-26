// Meta-Foundations native C++20 engine: reads one JSON request on stdin, writes one JSON response on stdout.
// Zero persistent state; thin I/O shell over api/cpp/science/foundational_econ_urban.hpp.

#include <science/foundational_econ_urban.hpp>

#include <iostream>
#include <iterator>
#include <string>

int main() {
  try {
    const std::string input((std::istreambuf_iterator<char>(std::cin)), std::istreambuf_iterator<char>());
    const auto req = science::Json::parse(input);
    const auto res = science::meta_foundations::answer(req);
    std::cout << res.dump() << "\n";
    return 0;
  } catch (const std::exception& ex) {
    science::Json err = science::Json::object({{"error", std::string(ex.what())}});
    std::cout << err.dump() << "\n";
    return 1;
  }
}
