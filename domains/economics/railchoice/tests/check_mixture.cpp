#include "support.hpp"
#include <economics/railchoice/mixture.hpp>
#include <random>

namespace {
using namespace test;
void identified(Suite& s) {
  const auto a = Rectangular::from_rows({{0,impossible},{0,impossible},{impossible,0}});
  const Mixture fit(a, {.4,.6}, .5);
  const double p = (2./3 + .2) / 1.5;
  s.check("penalized binomial frequency", fit.mass()[0] - p, 1e-10);
  s.check("mean log likelihood", fit.mean_log_likelihood() - (2*std::log(p)+std::log(1-p))/3, 1e-10);
  s.check("simplex stationarity", fit.gap(), 2e-10);
  s.check("posterior with impossible type", fit.posterior()(2,0), 0);
  auto e = fit.estimate({5,2});
  s.check("expected benefit", e.value - 2 - 3*p, 1e-10);
  s.check("panel influence", e.influence[0] - 2./3, 1e-10);
  s.check("second-class influence", e.influence[2] + 4./3, 1e-10);
  s.check("equal independent panel SE", e.standard_error - 2./3, 1e-10);
  auto r = fit.profile({1,0},.01,1e-8);
  auto wider = fit.profile({1,0},.1,1e-8);
  s.require("nested level sets", wider.lower.value < r.lower.value && r.upper.value < wider.upper.value);
  for (auto x : {r.lower,r.upper}) {
    s.check("feasible witness", x.value - x.mass[0], 1e-14);
    s.check("witness objective", fit.drop(x.mass) - x.loss, 1e-12);
    s.require("positive loss below budget", x.loss > 0 && x.loss <= .01 && x.gap < 1e-8);
    // Exact objective drop = 1.5 times Bernoulli reverse KL.
    auto drop = [p](double trial) {
      return 1.5*(p*std::log(p/trial)+(1-p)*std::log((1-p)/(1-trial)));
    };
    s.check("analytic objective", drop(x.value) - x.loss, 1e-12);
    const double beyond = x.value + std::copysign(x.gap + 1e-9, x.value-p);
    s.require("outer certificate", drop(beyond) > .01);
  }
  const auto shifted = fit.profile({-2.,2.},.01,1e-8);
  s.check("contrast reversal", shifted.upper.value - (2-4*r.lower.value), 5e-8);
}

void ambiguity(Suite& s) {
  const auto logs = Rectangular::from_rows({{-3,-3,-3},{-7000,-7000,-7000}});
  const Mixture fit(logs,{.2,.3,.5},.01);
  s.check("uninformative panels leave reference untouched", fit.mass()[0] - .2, 1e-15);
  s.check("row maximum restored", fit.mean_log_likelihood() + 3501.5, 1e-12);
  auto e = fit.estimate({1,2,3});
  s.check("zero sampling variance despite unresolved preferences", e.standard_error, 1e-14);
  auto r = fit.profile({1,2,3},.02);
  s.require("wide loss profile", r.upper.value - r.lower.value > 1.5);
  auto constant = fit.profile({5,5,5},.02);
  s.check("constant profile", constant.lower.value - 5, 1e-13);
  s.check("constant gap", constant.upper.gap, 0);
  const Mixture split(Rectangular::from_rows({{-.3,-1.2,-1.2},{-.7,-.1,-.1}}),{.5,.1,.4},.01);
  const Mixture plain(Rectangular::from_rows({{-.3,-1.2},{-.7,-.1}}),{.5,.5},.01);
  s.check("aggregating observational twins", split.mass()[0] - plain.mass()[0], 1e-9);
  s.check("prior ratio determines twin split", split.mass()[1]/split.mass()[2] - .25, 1e-9);
}

void check_em(Suite& s) {
  std::mt19937 generator(211);
  std::uniform_real_distribution<double> draw(-12.,0.);
  for (std::size_t k : {2,3,4,7,11,17})
    for (double strength : {.02,.15,.7}) {
      Rectangular logs(16,k);
      for (auto& x : logs.a) x = draw(generator);
      const Vector prior(k,1./k);
      const Mixture model(logs,prior,strength);
      Vector weights = prior;
      for (int step = 0; step < 3000; ++step) {
        Vector next(k,strength/k);
        for (std::size_t i = 0; i < logs.rows; ++i) {
          double total = 0;
          for (std::size_t j = 0; j < k; ++j) total += std::exp(logs(i,j))*weights[j];
          for (std::size_t j = 0; j < k; ++j)
            next[j] += std::exp(logs(i,j))*weights[j]/total/logs.rows;
        }
        double change = 0;
        for (std::size_t j = 0; j < k; ++j) {
          next[j] /= 1+strength;
          change = std::max(change,std::abs(next[j]-weights[j]));
        }
        weights.swap(next);
        if (change < 1e-13) break;
      }
      double delta = 0;
      for (std::size_t j = 0; j < k; ++j) delta = std::max(delta,std::abs(model.mass()[j]-weights[j]));
      s.check("independent EM fixed point",delta,1e-8);
      s.check("gradient certificate",model.gap(),2e-10);
      Vector contrast(k);
      for (auto& x : contrast) x = draw(generator);
      const auto e = model.estimate(contrast);
      s.check("respondent influences centered", std::accumulate(e.influence.begin(),e.influence.end(),0.),1e-11);
    }
}

void invalid(Suite& s) {
  const auto a = Rectangular::from_rows({{0,0},{0,0}});
  auto fit = Mixture(a,{.5,.5},.05);
  rejects(s, "incompatible prior", [&] { Mixture model(a,{1},1); });
  rejects(s, "no regularization", [&] { Mixture model(a,{.5,.5},0); });
  rejects(s, "zero prior mass", [&] { Mixture model(a,{1,0},1); });
  rejects(s, "nonfinite likelihood", [&] { Mixture model(Rectangular::from_rows({{0},{missing}}),{1},1); });
  rejects<std::domain_error>(s, "all types impossible",
                              [&] { Mixture model(Rectangular::from_rows({{0},{impossible}}),{1},1); });
  rejects(s, "negative allowance", [&] { fit.profile({1,2},-.1); });
  rejects(s, "negative tolerance", [&] { fit.profile({1,2},1,-.1); });
  rejects(s, "invalid contrast", [&] { fit.estimate({missing,1}); });
  rejects(s, "incomplete distribution", [&] { fit.drop({.6,.2}); });
}
} // namespace

int main() {
  test::Suite s;
  identified(s);
  ambiguity(s);
  check_em(s);
  invalid(s);
  return s.done();
}
