// Data are prepared in swiss.py. One persistent latent type per person.
#include <economics/railchoice/service.hpp>
#include <array>
#include <iomanip>
#include <iostream>

namespace {
using namespace economics::railchoice;

void print(const Vector& v) {
  for (double x : v) std::cout << ' ' << x;
}

std::vector<Taste> support(bool compressed) {
  std::vector<Taste> grid;
  for (double scale : {.08,.25,.8})
    for (double time : {8.,24.,56.})
      for (double headway : {0.,6.,18.})
        for (double change : {0.,3.,9.}) {
          if (compressed) grid.push_back({scale, .75*time, .75*headway, .75*change});
          else grid.push_back({scale,time,headway,change});
        }
  return grid;
}

void run(int variant, const std::vector<Panel>& train, const std::vector<Panel>& test) {
  const auto grid = support(variant == 2);
  const double strength = variant == 1 ? .10 : .02;
  const Vector prior(grid.size(), 1./grid.size());
  const Mixture model(histories(train, grid), prior, strength);
  std::cout << "fit " << variant << ' ' << model.mean_log_likelihood() << ' ' << model.objective()
            << ' ' << model.gap();
  print(model.mass());
  std::cout << '\n';

  for (const auto& panel : test) {
    auto f = forecast(panel, grid, model.mass());
    std::cout << "test " << variant << ' ' << f.log_evidence << ' ' << f.brier;
    for (const auto& p : f.predictions) std::cout << ' ' << p[0];
    for (const auto& o : panel)
      std::cout << ' ' << forecast(std::span(&o,1), grid, model.mass()).predictions[0][0];
    std::cout << ' ' << forecast(panel, grid, prior).log_evidence << '\n';
  }

  const Menu before{{45,12,30,0},{32,13,30,1}};
  Menu after = before;
  after[1].headway = 15;
  after[1].fare += 1.5;
  const auto policy = compare(grid,before,after,1,1);
  std::cout << "policy " << variant;
  for (const auto& v : {policy.passengers, policy.after, policy.revenue, policy.benefit, policy.losses}) {
    const auto estimate = model.estimate(v);
    std::cout << ' ' << estimate.value << ' ' << estimate.standard_error;
  }
  const auto fare = fare_for_share(model,grid,after,1,.45,0,50);
  std::cout << ' ' << fare.amount << ' ' << fare.share << ' ' << fare.slope << ' ' << fare.standard_error << '\n';
  if (variant == 0) {
    for (double allowance : {.005,.02}) {
      auto p = model.profile(policy.benefit,allowance,1e-7);
      std::cout << "profile " << variant << ' ' << allowance;
      for (const auto& witness : {p.lower,p.upper}) {
        std::cout << ' ' << witness.value << ' ' << witness.loss << ' ' << witness.gap;
        print(witness.mass);
      }
      std::cout << '\n';
    }
  }
}
} // namespace

int main() try {
  std::cout << std::setprecision(17);
  std::vector<Panel> train, test;
  for (int i = 0; i < 388; ++i) {
    Panel person;
    for (int j = 0; j < 9; ++j) {
      unsigned chosen;
      if (!(std::cin >> chosen) || (chosen != 1 && chosen != 2)) throw std::invalid_argument("expected 1 or 2");
      Observation task{Menu(2),chosen-1};
      for (auto& r : task.routes)
        if (!(std::cin >> r.minutes >> r.fare >> r.headway >> r.interchanges))
          throw std::invalid_argument("incomplete rail alternative");
      person.push_back(task);
    }
    (i%4 == 3 ? test : train).push_back(person);
  }
  std::cin >> std::ws;
  if (!std::cin.eof()) throw std::invalid_argument("surplus observations");
  for (int variant : {0,1,2}) run(variant, train, test);
} catch (const std::exception& error) {
  std::cerr << error.what() << '\n';
  return 1;
}
