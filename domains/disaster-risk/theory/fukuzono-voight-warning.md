# Accelerating-Creep Failure Warning: Fukuzono (1985) and Voight (1988)

## 1. Governing Differential Law (`disaster_risk::warning`)

Tertiary accelerating creep in slopes, rock masses, and volcanic edifices is modeled by the differential law of Voight (1988):

$$\frac{d^2 \Omega}{dt^2} = A \left(\frac{d\Omega}{dt}\right)^\alpha, \qquad A > 0,\ \alpha > 1,$$

where $\Omega(t)$ denotes cumulative displacement (or seismic/strain proxy) and $v(t) = \dot{\Omega}(t) > 0$ its rate. Integrating from initial state $(t_0, v_0)$ yields a finite-time blow-up singularity at exact failure time:

$$t_f = t_0 + \frac{1}{A(\alpha - 1) v_0^{\alpha - 1}}, \qquad v(t)^{1 - \alpha} = A(\alpha - 1)(t_f - t).$$

In the canonical Fukuzono (1985) case $\alpha = 2$, inverse velocity $\Lambda(t) = 1 / v(t) = A(t_f - t)$ collapses strictly linearly toward zero, crossing the horizontal time axis identically at $t = t_f$ (Lean theorems `E11`–`E15`). Fitting $y_i = v_i^{1 - \alpha} = b + m t_i$ by ordinary least squares recovers $\hat{t}_f = -b/m$ whenever $m < 0$, paired with first-order delta-method standard error $\sigma(\hat{t}_f) = \mathrm{SE}(\hat{y}(\hat{t}_f)) / |m|$.

## 2. Epistemic Standing

The ODE integration, zero-crossing invariance, and noise-free regression recovery are exact Grade~A mathematical identities. Application to field slope instrumentation carries Grade~B/C empirical uncertainty (pore-pressure transitions, measurement noise, non-stationary $\alpha$) and must always be treated as a research diagnostic alongside site-specific geotechnical monitoring rather than a sole operational life-safety trigger.

## References

- Fukuzono, T. (1985), A new method for predicting the failure time of a slope, *Proc. 4th International Conference and Field Workshop on Landslides*, Tokyo, 145–150.
- Voight, B. (1988), A method for prediction of volcanic eruptions, *Nature* 332, 125–128.
