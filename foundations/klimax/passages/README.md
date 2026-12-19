# Transition paths in finite records

Link `klimax::passages` for changing finite Markov chains. A completed passage starts at the last visit to A and ends at the next visit to B, with only interior states in between. An A→B edge takes one step. A record beginning in the interior has no known source. A trailing departure that has yet to reach either region remains unresolved.

```cpp
#include <klimax/passages/conditioned.hpp>
#include <klimax/passages/excursions.hpp>
#include <iostream>
int main() {
  using namespace klimax::passages;
  Table p{{.2,.8,0},{.2,.4,.4},{.3,0,.7}};
  Chain c{{1,0,0},{p,p,p}};
  Partition sets{Region::source,Region::interior,Region::target};
  auto f = paths(c,sets);
  std::cout << f.expected_count << '\n';
  Table evidence(4,Vector(3,1));
  evidence.back() = {0,0,1};
  auto observed = condition(c,evidence);
  std::cout << excursions(observed.posterior,sets).mean << '\n';
}
```

## Which question does each calculation answer?

* [`first_visit`](include/klimax/passages/paths.hpp) stops on the first encounter with either region, including time zero. Its two time distributions and remaining mass sum to one.
* `paths` counts every completed A→B passage. At time \(t\), let \(u_t(i)\) be the joint mass in state \(i\) whose most recent region since the start is A. Propagate it forward, replacing it by the full marginal on A and zero on B. The forward committor \(q_t\) is the probability of reaching B before A by the end. Propagate it backward with value one on B, zero on A and zero in the terminal interior. Then \(u_t(i)P_t(i,j)q_{t+1}(j)\) is the probability of traversing an edge during a complete passage. Sum edges leaving A to obtain the expected count and all edges for total expected duration. `last_source` is zero off marginal support. The [finite-time theory of Helfmann et al.](https://publications.imp.fu-berlin.de/2591/1/Helfmann2020_Article_ExtendingTransitionPathTheoryP.pdf) provides the underlying path identities.
* [`excursions`](include/klimax/passages/excursions.hpp) propagates a count distribution with a flag for a previous A visit. A separate age recursion gives expected numbers of successful and returning excursions by duration. Consecutive A observations do not count as a return. The pending vector is a probability by age at the end.
* [`condition`](include/klimax/passages/conditioned.hpp) accepts nonnegative local observation likelihoods at every epoch, with ones at missing epochs. It uses log likelihoods of future observations to reweight the initial distribution and each transition row. Unreachable rows with impossible futures retain their prior law. A wholly impossible record raises an exception. The resulting chain conditions on future observations and is suitable for reconstruction. Forecasts must use only information available at issue time.
* `count_gradient` differentiates expected count with respect to every transition logit, keeping other rows and the initial law fixed. It combines state and flag masses with future expected counts centered within each row. This holds structural zeros fixed. Evaluating it on a posterior chain perturbs that chain directly.

All transition rows and the initial law must sum to one within \(2\times10^{-12}\). For \(H\) transitions and \(n\) states, the dense calculations take \(O(Hn^2)\) time except the count and age recursion, which takes \(O(H^2n^2)\) time and \(O(Hn)\) additional memory. Extremely small posterior probabilities may round to zero. [The Pacific study](pacific.md) compares the count distribution with a separate generating function. Small-chain tests enumerate trajectories and perturb each row logit.
