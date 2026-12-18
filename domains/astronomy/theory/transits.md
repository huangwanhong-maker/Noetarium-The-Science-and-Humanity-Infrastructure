---
title: Planets Crossing Their Stars
status: draft
implemented-by:
  - domains/astronomy/transits/
  - domains/astronomy/transit_inference/
  - foundations/tyche/time_series/include/tyche/time_series/box_search.hpp
  - foundations/tyche/time_series/include/tyche/time_series/running.hpp
references: [Winn2010, SeagerMallenOrnelas2003, MandelAgol2002, KovacsZuckerMazeh2002, Jenkins2002, PontZuckerQueloz2006, Thompson2018, Christiansen2016]
---

# Planets Crossing Their Stars

A planet whose orbit is seen nearly edge-on passes before its star once a period and takes away a little of its light: a part in a hundred for Jupiter before the Sun, 84 parts in a million for the Earth. This note states the geometry, the light lost, how such a dip is told from noise, and what one light curve cannot tell.

Periods and durations are in days; $k = R_p/R_\star$ is the planet's radius and $\alpha = a/R_\star$ the orbit's, in the star's; orbits are circular.

## 1. Geometry

**Proposition 1 (the star's density fixes the orbit's size).** Let a planet of negligible mass move on a circular orbit of period $P$ about a star of mean density $\rho_\star$. Then

$$\alpha^3 = \frac{G \rho_\star P^2}{3\pi}. \tag{1}$$

*Proof.* Kepler's third law gives $a^3 = G M_\star P^2/(4\pi^2)$. Divide by $R_\star^3$ and put $M_\star = \tfrac43 \pi \rho_\star R_\star^3$. ∎

*Remark.* So the star says beforehand how long a transit at each period may last. The search uses this to choose the durations it tries, and the tests to ask whether a dip lasts as a planet's would (Seager and Mallén-Ornelas 2003).

**Proposition 2 (durations).** With $i$ the orbit's inclination and $b = \alpha\cos i$ the impact parameter, the centres are, at phase $\varphi = 2\pi(t - t_0)/P$, at the sky distance

$$z(\varphi) = \sqrt{(\alpha\sin\varphi)^2 + (b\cos\varphi)^2}, \tag{2}$$

the planet in front where $\cos\varphi > 0$; and the time from first to last contact is

$$T_{14} = \frac{P}{\pi}\arcsin\frac{\sqrt{(1 + k)^2 - b^2}}{\alpha\sin i}. \tag{3}$$

*Proof.* Put the observer along $\mathbf{z}$ and the orbit's node along $\mathbf{x}$: the planet is at $\alpha(\sin\varphi,\ -\cos i\cos\varphi,\ \sin i\cos\varphi)$, whose first two coordinates have the length (2). The discs touch when $z = 1 + k$. Writing $\cos^2\varphi = 1 - \sin^2\varphi$ in (2), $\sin^2\varphi\,(\alpha^2 - b^2) = (1 + k)^2 - b^2$, and $\alpha^2 - b^2 = \alpha^2\sin^2 i$. ∎

A point crossing the middle of the disc takes $D_0 = (P/\pi)\arcsin(1/\alpha)$, which grows as $P^{1/3}$ by (1): 13 hours at a year for the Sun, 1.8 hours at a day.

**Proposition 3 (how many are seen).** If the orbit's pole is uniform on the sphere, a planet is seen to transit, whole or grazing, with probability $(1 + k)/\alpha$.

*Proof.* Then $\cos i$ is uniform on $[-1, 1]$, and a transit needs $|b| = \alpha|\cos i| < 1 + k$. ∎

For the Earth before the Sun it is 1 in 215. A search that finds one planet like the Earth has therefore found the mark of some two hundred.

## 2. The Light Lost

Let the disc have the brightness $I(\mu)$, $\mu = \sqrt{1 - r^2}$, at $r$ stellar radii from its centre. A dark disc of radius $k$ with its centre at $z$ covers, of the circle of radius $r$, the arc of half-angle $\kappa(r)$, which is $\pi$ for $r \le k - z$, and $\arccos\frac{z^2 + r^2 - k^2}{2zr}$ for $|z - k| < r < z + k$, and nothing otherwise. The star's light is then

$$F(z) = 1 - \frac{\int_0^1 I\!\left(\sqrt{1 - r^2}\right) 2\kappa(r)\, r\, dr}{\int_0^1 I\!\left(\sqrt{1 - r^2}\right) 2\pi r\, dr}. \tag{4}$$

For $I(\mu)/I(1) = 1 - u_1(1 - \mu) - u_2(1 - \mu)^2$ the integral is Mandel and Agol's (2002) in elliptic integrals. It is computed here as it stands, for any law, with the substitution $r = m - h\cos\theta$ that turns the square-root ends of $\kappa$ and of $\mu$ at the limb into smooth ones. Against quadrature in thirty digits the error is below $10^{-12}$ in the checks' 56 cases.

*Remark.* A uniform disc loses $k^2$. The Sun's is brighter at its middle by a fifth than on average, so the depth gives $k$ to some tenth until the limb is fitted. Long exposures blunt a short transit further, so the light is averaged over the exposure.

### Measuring the shape from exposures

[Transit inference](../transit_inference/) follows an eccentric orbit through each exposure and propagates the covariance of the stellar signal through the same integration. Fit instrumental baselines for individual events and compare assumptions about limb darkening and contaminating flux. In the [TrES-2b example](../transit_inference/kepler.md), four short-cadence transits determine the planet parameters. The fitted orbit is then tested against fourteen long-cadence events. The analysis uses the quiet parts of the later windows to choose the noise model.

## 3. How Strong a Dip Is

The star's slow course is taken away, and what is left is searched for the periodic box of least squares ([tyche](../../../foundations/tyche/time_series/README.md), decision 0039). A box of depth $\hat\delta$ and error $\sigma_\delta$ has $S = \hat\delta/\sigma_\delta$. Least squares makes $S$ the largest, and $S$ is not what tells a planet.

Let a train of boxes have $n$ events, the depth of event $j$ being $d_j$ with the same error $e$, so that $\hat\delta = \bar d$ and $S = \sqrt n\,\bar d/e$. Let $q = \max\!\left(1, \sqrt{\tfrac{1}{n - 1}\sum_j (d_j - \bar d)^2/e^2}\right)$, Birge's ratio. The *strength* of the train is $S^* = S/q$.

**Proposition 4 (an accident).** If one event is $A e$ deep, $A \ge \sqrt n$, and the others are nothing, then $S = A/\sqrt n$ and $S^* = 1$.

*Proof.* $\bar d = Ae/n$, and $\sum_j (d_j - \bar d)^2 = A^2e^2(1 - 1/n)$, so $q = A/\sqrt n$. ∎

So a pixel struck once, however hard, adds no more than one error's strength to a train at any period, where its $S$ passes the threshold at thousands of them.

**Proposition 5 (the wrong period).** Let a planet's $n$ events each be $Ae$ deep, without noise: its strength is $A\sqrt n$. Read at half its period (with $2n$ events, every second one empty) its strength is at most $A\sqrt{n/2}$, and below $\sqrt{2n}$ however deep it is. Read at twice its period it is $A\sqrt{n/2}$.

*Proof.* At half the period $\bar d = Ae/2$ and $S = A\sqrt{n/2}$, while $\sum_j (d_j - \bar d)^2/e^2 = nA^2/2$, so $q \ge \sqrt{nA^2/(2(2n - 1))} > A/2$ and $S^* < \sqrt{2n}$; and $q \ge 1$. At twice the period half the events are lost. ∎

$S$ alone has the same order here. But two eclipses in turn, of depths that differ, are told apart by $S^*$ where $S$ would join them: at half the true period the events disagree.

Two amendments are made to $S^*$. What stands more than four errors above the median event is first drawn down to that, since a few accidents among hundreds of events would otherwise add their whole depth and little scatter, and one upon a real transit would spoil it. And an event's error is given what the sampling adds: an exposure at the edge of a box may hold the dip or half miss it, so that a depth taken from $m$ exposures is uncertain by a half of $1/m$ of itself. Without this the deepest eclipses, measured to a part in thousands, would disagree with themselves.

**Threshold.** The largest $S^*$ of a search is the largest of some $10^5$ dependent statistics. Three levels are held together:

1. 7.1, at which white noise passes once among $10^5$ stars watched for four years (Jenkins 2002);
2. what the star's own light reaches with probability 0.01 when its blocks are put in a random order, by Gumbel's law fitted to ten such searches;
3. the strongest periodic *rise* in its light. Nothing that crosses a star brightens it, so a rise is a measure of what the star and the telescope do by themselves.

Correlated noise enters every error through the factor $F(D)$ by which means over a duration $D$ scatter beyond what single exposures say (Pont, Zucker and Queloz 2006).

## 4. What a Planet Would Not Do

A light curve proves no planet. It can refuse one. The tests of `vetting.hpp` follow the last Kepler catalogue's (Thompson et al. 2018, appendix A): a signal that shares an earlier one's period or a small ratio of it; too few events, or one that carries the rest; a star that swings with the period at every phase; a second dip deeper than a planet's reflected light could give; odd events deeper than even ones; a body larger than thirty Earths. What fails one is a false positive with its reason. What fails none is *undecided* where a test that tells a dip from the star's own swings could not be asked: fewer than three events, no phase left beside the dip to compare it with, or so little light left beside the star's other signals that its noise was never measured. The rest is a *candidate*, and no more is claimed.

A star that swings comes apart in the search: its trough is found and set aside, then the next part of the swing at the same period or, where spots drift, at one a thousandth off. With the first part gone the others no longer look like a swing. So what was refused for swinging is put back into the light when a later dip is compared with the rest of its phase. A planet before such a star pays for it, since the swing folded on its period counts as noise.

**Proposition 6 (reflected light).** A planet that scatters all the light it receives, as a Lambert sphere, adds $\tfrac23 (k/\alpha)^2$ of its star's light when seen full, and takes that much away when it passes behind.

*Proof.* It receives the fraction $\pi R_p^2/(4\pi a^2) = k^2/(4\alpha^2)$ of the star's light. Sent equally to all sides, that would add the same fraction to what an observer sees. A Lambert sphere seen full is $8/3$ times as bright as that. ∎

The tests allow $(k/\alpha)^2$, a geometric albedo of 1, as the catalogue's do: 350 parts in a million for HAT-P-7 b, the hottest giant tried here. A second dip that exceeds it by more than twice its own error, or is more than a tenth of the first, is another star's.

*Caveat.* The planet's own heat is not in the bound. A giant hotter than those known at Kepler's wavelengths could be refused for it.

**What one light curve cannot tell.** The star's image on Kepler's detector spreads over several pixels, each four seconds of arc wide, and its light is the sum of what falls there. If a fainter star among it is eclipsed by a companion, the sum shows a shallow dip, flat or pointed as the eclipse is, at a strict period, with no second one if the two stars are unlike. Nothing here refuses it. The mission did, by measuring whether the image moved during the dip, which needs the pixels. The trial ([record](../../../research/experiments/2026-12-15-planets-crossing-their-stars/README.md)) holds five such stars for this reason.

## 5. What Is Missed

A search that finds nothing has said something only if it would have found what is asked about. That is measured: planets of known size and period are put into the star's own light, at any phase and impact parameter, and looked for (Christiansen et al. 2016). The share found, with Wilson's interval, is the search's completeness there. It is about planets that transit; how many do is Proposition 3's.

## 6. References

- Christiansen, J. L., et al. (2016), Measuring transit signal recovery in the Kepler pipeline. III, *ApJ* 828, 99.
- Hippke, M., et al. (2019), Wōtan: comprehensive time-series detrending in Python, *AJ* 158, 143.
- Jenkins, J. M. (2002), The impact of solar-like variability on the detectability of transiting terrestrial planets, *ApJ* 575, 493.
- Kovács, G., Zucker, S. and Mazeh, T. (2002), A box-fitting algorithm in the search for periodic transits, *A&A* 391, 369.
- Mandel, K. and Agol, E. (2002), Analytic light curves for planetary transit searches, *ApJ* 580, L171.
- Pont, F., Zucker, S. and Queloz, D. (2006), The effect of red noise on planetary transit detection, *MNRAS* 373, 231.
- Seager, S. and Mallén-Ornelas, G. (2003), A unique solution of planet and star parameters from an extrasolar planet transit light curve, *ApJ* 585, 1038.
- Thompson, S. E., et al. (2018), Planetary candidates observed by Kepler. VIII, *ApJS* 235, 38.
- Winn, J. N. (2010), Exoplanet transits and occultations, in S. Seager (ed.), *Exoplanets*, University of Arizona Press; arXiv:1001.2010.
