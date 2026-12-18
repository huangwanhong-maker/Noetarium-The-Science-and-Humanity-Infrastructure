# Nuclear wavepackets on coupled electronic surfaces

Two different experiments can start with the same packet approaching an avoided crossing. How much of it ends up in each electronic channel? How would the branching change at one specified collision energy? The first experiment integrates over the whole incident spectrum. The second resolves the phases and speeds of incoming and outgoing waves. The example below runs both calculations from a single trajectory.

The C++20 target `molecular_science::quantum_dynamics` provides the namespace `molecular_science::quantum_dynamics::packet`. It evolves nuclear amplitudes coherently on a user-supplied, time-independent, Hermitian matrix potential. It can also calculate a polarized absorption spectrum following a vertical excitation. See [Born–Oppenheimer dynamics](README.md) for classical trajectories with electronic energies and forces calculated on demand.

| Header | Main operations |
|---|---|
| [wavepackets.hpp](include/molecular_science/quantum_dynamics/wavepackets.hpp) | Define a product grid and coupled surfaces, prepare a state, apply the Hamiltonian, measure electronic coherence, project onto bands and compute a Berry phase |
| [split_operator.hpp](include/molecular_science/quantum_dynamics/split_operator.hpp) | Propagate, record the state, absorb outgoing probability and check time refinement |
| [scattering.hpp](include/molecular_science/quantum_dynamics/scattering.hpp) | Record currents and extract complex scattering amplitudes at selected energies in one dimension |
| [photoexcitation.hpp](include/molecular_science/quantum_dynamics/photoexcitation.hpp) | Prepare a dipole-weighted packet, compute its autocorrelation and evaluate spectral density directly or by FFT |

## A nonadiabatic collision

The single avoided crossing of [Tully (1990)](https://doi.org/10.1063/1.459170) has two electronic channels. The [benchmark parameters](https://jianliugroup-pku.github.io/GroupPage/tutorial-nadbms/tutorial-nadbms.html) give an incoming threshold of −0.01 hartree in channel 0 on the left. On the right the same channel has a higher threshold of +0.01. At total energy 0.026 the incoming momentum is 12 and the transmitted momenta are 8 and 12. Squared wave heights alone give the wrong branching ratio.

```cpp
#include <molecular_science/quantum_dynamics/scattering.hpp>
#include <iomanip>
#include <iostream>

int main() {
  using namespace molecular_science::quantum_dynamics::packet;
  Hamiltonian h(Grid({{2048, -40., 80./2048, 2000.}}), 2, [](const Coordinates& x) {
    Matrix v(2);
    v(0,0) = std::copysign(-.01 * std::expm1(-1.6 * std::abs(x[0])), x[0]);
    v(1,1) = -v(0,0);
    v(0,1) = v(1,0) = .005 * std::exp(-x[0]*x[0]);
    return v;
  });
  const auto input = gaussian(h.grid(), {{-20., 1.2, 12.}}, {1., 0.});
  const Step step{2., 2, Absorber{0, 12., 12., .03, 3}};
  const Detectors planes{768, 1280, {-.01, .01}, {.01, -.01}, 2.e-9};
  const Scattering run(h, input, step, 8400, planes, 2);
  const auto& final = run.evolution();
  const auto at = run.column(.026, 0, 1.);
  std::cout << std::setprecision(10);
  for (std::size_t c = 0; c < 2; ++c)
    std::cout << c << "  " << final.upper_loss[c]
              << "  " << std::norm(at.transmitted[c]) << '\n';
  std::cout << "Remaining probability  " << final.remaining_probability
            << "\nBalance error  " << final.balance_error
            << "\nScattering closure error  " << at.closure_error
            << "\nUnwanted incident fraction  " << at.other_incident_ratio
            << "\nFinal detector density  " << run.endpoint_density()[1] << '\n';
}
```

| Outgoing channel on right | Absorbed packet probability | Transmission at 0.026 | Independent stationary solution |
|---|---:|---:|---:|
| 0 | 0.218598 | 0.218449 | 0.218447 |
| 1 | 0.781398 | 0.781549 | 0.781551 |

The small shortfall in the last two columns is mainly reflection. The packet calculation also retains about 1.7 × 10⁻⁶ of the input on the grid. A nearly closed probability balance alone cannot distinguish accurate propagation from an inadequate absorber.

## Coordinates, units and state

All packet APIs use **atomic units**. Coordinates and widths are in bohr, masses in electron masses, momenta in ħ per bohr, energies in hartree, time in ħ per hartree and dipoles in elementary charge times bohr. The classical trajectory module uses different units.

- An `Axis` contains `{points, origin_bohr, spacing_bohr, mass_me}`. Axis $d$ samples $x_j=x_0+j\Delta x$ over one period of length $N_d\Delta x$ without a repeated endpoint. The last axis varies fastest. `grid.point(p)` gives all coordinates at flat index `p`.
- A `State` has entries `state[c][p]` equal to $\sqrt{\prod_d\Delta x_d}\,\Psi_c(x_p)$. The Euclidean squared norm `probability(state)` is the quadrature integral. `grid.volume()` returns the volume of **one cell**. `overlap(a,b)` conjugates its first argument. `normalize` operates in place.
- `gaussian` multiplies factors $\exp[-(x-x_0)^2/(4\sigma^2)+ik_0(x-x_0)]$ by the complex channel amplitudes and normalizes on the finite grid. Each factor takes `{center_bohr, sigma_bohr, momentum_au}`. Here $\sigma$ is the position standard deviation of the probability distribution. The continuum momentum standard deviation is $1/(2\sigma)$. A legal central momentum can still have an aliased tail.

The model is

$$
H = I\sum_d \frac{-\partial_d^2}{2m_d} + V(x).
$$

Use Cartesian or separable rectilinear coordinates with constant masses and a **fixed orthonormal electronic basis**. A position-dependent change of electronic basis introduces derivative couplings into the kinetic operator. Supplying only the pointwise adiabatic energies then loses transitions. This model omits those derivative terms, curvilinear metric factors, rotational couplings, baths and explicit time-dependent fields. The electronic surfaces, their mutual phases and their asymptotic channel labels must come from the caller.

`Hamiltonian` samples `V` once and caches its eigensystem. It checks the matrix shape, finiteness, Hermiticity, orthonormality and the scaled eigenproblem residual. `apply` transforms each channel with the Calx forward DFT (negative exponential, unscaled), multiplies by $\sum_d k_d^2/(2m_d)$ and applies the inverse DFT divided by the number of grid points. It adds `V` in position space. Frequencies are signed multiples of $2\pi/(N_d\Delta x_d)$ with the even-grid Nyquist mode assigned negative momentum.

With $N=\prod_d N_d$ points and $M$ channels, the local matrices require $O(NM^2)$ storage. The unitary factors are precomputed. A propagation step costs roughly $O(MN\log N+NM^2)$ for efficient FFT sizes. Grid size grows exponentially with mode count. A small set of coupled coordinates is the practical use case.

## Propagation, observables and convergence

`SplitOperator(h, Step{dt, order})` uses a symmetric step

$$
S_2(t)=e^{-itV/2}\,e^{-itT}\,e^{-itV/2}.
$$

Order 4 composes $S_2(rt)S_2((1-2r)t)S_2(rt)$ with $r=1/(2-2^{1/3})$. Adjacent local factors are combined. The method is reversible at fixed step with no absorber. In exact arithmetic each such step conserves norm. The physical energy and complex phase still have splitting errors. [Choi and Vaníček](https://arxiv.org/abs/1903.04946) compare higher-order compositions for diabatic dynamics and discuss the [adiabatic formulation](https://arxiv.org/abs/1902.04661) separately.

`evolve(input, steps, observer, stride)` passes `(step_index, time_au, const State&)` to the observer initially, at each stride and on the last step. Copy a state inside the callback to retain it. The input is passed by value and the result includes the final state. Negative steps enable a reversal test without absorption. The operator rejects zero or non-normal time steps, unsupported orders and phase arguments of magnitude at least $2^{40}$ radians. Keep physically important phase increments much smaller. Subtracting a constant reference from all potentials can help if the incident and detector energies are shifted consistently.

```cpp
#include <molecular_science/quantum_dynamics/split_operator.hpp>
#include <iostream>

int main() {
  using namespace molecular_science::quantum_dynamics::packet;
  Hamiltonian h(Grid({{128, -12., 24./128, 1.}}), 1, [](const Coordinates& q) {
    Matrix v(1);
    v(0,0) = .5*q[0]*q[0];
    return v;
  });
  const auto psi = gaussian(h.grid(), {{-2., std::sqrt(.5), .51}});
  const auto result = refine_time(h, psi, {.2, 4}, 5, 1.e-6, 7);
  if (!result.converged) return 1;
  const auto obs = observe(h, result.finest.state);
  std::cout << obs.mean_position_bohr[0] << "  " << obs.energy_hartree
            << "  " << obs.edge_probability << "  " << obs.high_momentum_probability << '\n';
}
```

At time 1 the harmonic packet center should be $-2\cos(1)+0.51\sin(1)$ and its energy 2.63005 hartree. `refine_time` holds the final time fixed. It halves the step and compares the final state with that of the preceding run using a phase-sensitive Hilbert distance divided by the initial norm. It also sums absolute changes of all side and channel losses divided by the initial probability. Both quantities must be within tolerance on two consecutive comparisons. The returned `history` exposes each comparison. On budget exhaustion `converged` is false and `finest` remains available. Agreement indicates time-step stability only for the tested observables.

`observe` reports raw `survival` and quantities **conditional on survival**. Its electronic density has entries $\sum_p\psi_{ip}\psi^*_{jp}/P$ with $P$ the remaining probability. The energy spread is $\|(H-\langle H\rangle)\psi\|/\sqrt P$ for the Hermitian Hamiltonian. Mean positions are ordinary Cartesian averages, unreliable across a periodic seam. Edge and high-momentum probabilities count a point once if any axis reaches the specified region. Defaults monitor the outer 5% on each side and momenta from 80% of Nyquist. Small probabilities at the final time can miss an earlier excursion. Sample the entire evolution and check box size and grid spacing separately.

## Electronic bands and conical intersections

`h.band(state, first, end, gap_hartree)` projects onto the local spectral subspace with ascending labels `[first,end)`. A degeneracy inside the cluster leaves its projector well-defined. If the lower or upper boundary gap fails to exceed both the supplied floor and $128\epsilon\max_j |E_j|$, all probability at that point goes to `unresolved`. The raw weights `selected + other + unresolved` sum to survival. Choose a physical gap floor large enough to cover surface noise.

The next example probes the lower band of a two-mode linear vibronic coupling model along a circle. The matrices are $V=(x^2+y^2)I/2+0.8(x\sigma_z+y\sigma_x)+g\sigma_y$. Changing $g$ from zero opens a gap $2|g|$ at the origin.

```cpp
#include <molecular_science/quantum_dynamics/wavepackets.hpp>
#include <iostream>

int main() {
  using namespace molecular_science::quantum_dynamics::packet;
  for (double g : {0., .4}) {
    std::vector<Matrix> loop;
    for (int j = 0; j < 128; ++j) {
      const double theta = 2*std::numbers::pi*j/128;
      const double x = std::cos(theta), y = std::sin(theta);
      Matrix v(2);
      v(0,0) = .5 + .8*x;
      v(1,1) = .5 - .8*x;
      v(0,1) = {.8*y, -g};
      v(1,0) = std::conj(v(0,1));
      loop.push_back(v);
    }
    const auto b = berry_phase(loop, 0);
    std::cout << std::abs(b.phase_rad) << "  " << b.minimum_gap_hartree
              << "  " << b.minimum_overlap << '\n';
  }
}
```

`berry_phase` takes the negative argument of the product of normalized consecutive overlaps, including the link from the last eigenvector to the first. Arbitrary pointwise eigenvector phases cancel. It rejects a degenerate sampled band or a link below `overlap_floor`. Check the minimum overlap and gap as the sampling is refined. A singularity between samples can escape detection. The absolute phase tends to half the solid angle $\pi(1-|g|/\sqrt{g^2+0.8^2})$, including $\pi$ for a real cone. A loop missing the real intersection gives zero.

The propagation check starts in channel 0 with a packet even in $y$. At $g=0$, reflection of $y$ combined with a sign change of channel 1 commutes with the Hamiltonian. The transferred amplitude must therefore be odd, with a node at $y=0$. The test observes substantial transfer and checks that turning on $g$ lifts the node. This symmetry test and the closed-loop phase test probe different features of the model. See [Ryabinkin and Izmaylov](https://arxiv.org/abs/1306.6387) for geometric phase and symmetry in conical-intersection dynamics.

## Where does the probability go?

An optional `Absorber{axis, lower_width_bohr, upper_width_bohr, height_hartree, power}` adds a scalar potential $-iW$ on the two ends of one axis. A zero width disables that side. In a layer of width $w$, $W=W_0(1-d/w)^p$ for distance $d<w$ from the outermost sample, and zero elsewhere. The default power is 3. The layers must be disjoint. Other axes remain periodic.

The local attenuation commutes with the potential matrix. The code applies $e^{-W\Delta t/2}$ before the first and after the last local factor. Each attenuation removes $(1-e^{-W\Delta t})|\psi_c|^2$ at that sample, accumulated with `expm1` for weak loss. The second-order scheme with positive time is required. The negative middle stage of the fourth-order composition would amplify outgoing waves.

`Evolution::balance_error` equals the initial probability minus the remaining probability and all recorded losses. `lower_loss` and `upper_loss` preserve the input normalization and use the fixed channel labels. A channel yield requires physically decoupled outgoing channels within the absorber and a converged observation time. Strong mixing there makes attribution basis-dependent. A thin or steep layer can reflect probability, while a weak layer can let it wrap across the periodic boundary. Either error can coexist with nearly perfect balance. Vary layer width, height and power independently of the interior resolution. [Muga et al.](https://doi.org/10.1016/j.physrep.2004.03.002) review absorbing potentials and [the optimized profiles of Shemer et al.](https://arxiv.org/abs/quant-ph/0508084) illustrate the importance of the momentum range.

## How the two-plane measurement works

Use `Scattering` for a one-dimensional beam incident from the left. Place the packet initially in free space to the left of the first plane and away from the absorbing layer. Use interior detector indices outside both absorbers. Every matrix entry on and exterior to either detector must match the specified diagonal thresholds within `tolerance_hartree`. Long-range potentials generally require a different channel basis or asymptotic matching. The finite threshold check does not bound the phase accumulated through an approximate free region.

The recorder saves $\Psi$ and $\partial_x\Psi$ at each plane in continuum normalization. It computes the derivative spectrally by multiplication by $ik$. The sample interval $\Delta$ is the positive time step times `stride`, which must divide the number of steps and leave at least two intervals. Time integrals use composite Simpson quadrature plus a final trapezoid for an odd number of intervals. `left_current()` and `right_current()` integrate $\mathrm{Im}(\Psi^*\partial_x\Psi)/m$ separately for each channel. Both count rightward flux positively. The left current includes the incident pulse and subtracts the reflected pulse.

For total energy $E$, define $F=\int_0^T e^{iEt}\Psi(x,t)\,dt$ and $G=\int_0^T e^{iEt}\partial_x\Psi(x,t)\,dt$. In an open channel of threshold $V_c$, $k=\sqrt{2m(E-V_c)}$ and $v=k/m$. Expanding into the two energy-normalized waves $e^{\pm ikx}/\sqrt{2\pi v}$ gives

$$
A_\pm(E) = \frac12\sqrt{\frac{v}{2\pi}}\,e^{\mp ikx}
  \left(F\pm\frac{G}{ik}\right).
$$

The velocity factor accounts for the density of states. The exponential removes propagation from the common coordinate origin to the detector. Changing that origin can change the scattering phase. The underlying time-dependent scattering approach is discussed in [Balint-Kurti's treatment](https://doi.org/10.1039/9781782620198-00115). [Time-dependent surface flux](https://arxiv.org/abs/1109.4053) is a related route for photoelectron spectra with different asymptotic states.

`column(E, incident_channel, minimum_incident_density)` exposes the directional coefficients at both planes. The incident density is $|A_{\mathrm{left},+}|^2$ in the chosen channel per hartree. Divide outgoing leftward and rightward coefficients by the incident amplitude to obtain `reflected` and `transmitted`. Summed squared moduli give `reflection` and `transmission`. Closed channels at or below threshold are flagged and contribute zero propagating flux. The division by $k$ is ill-conditioned very near opening. Resolve each incident channel in a separate run to build several columns.

Before interpreting a column, check all of the following.

1. The incident channel is open and its density exceeds a strictly positive floor. Set the floor above numerical noise for the input normalization. Results from the spectral tails are particularly sensitive to roundoff and incomplete sampling.
2. Every open channel satisfies $k\Delta x<\pi$ and the requested energy satisfies $|E|\Delta<\pi$. These enforced bounds cannot detect already aliased components. Reduce the recording stride, refine the propagation and check the incident bandwidth.
3. `endpoint_density()` gives the sum over channels and both planes at the initial and final times, per bohr. Both values should be negligible. Extend the run to check for a late outgoing pulse. Small residual population may matter for a narrow resonance.
4. `other_incident_ratio` sums incoming intensities in other channels on the left and from the right, divided by the selected incident intensity. Check that it is small and that `closure_error`, equal to $R+T-1$, is stable near zero. Neither diagnostic is forced to vanish.
5. Move the planes within the free regions, repeat with wider layers and compare integrated current with captured probability. The achievable energy resolution is typically of order $2\pi/T$ for total observation time $T$. Close sampling of requested energies does not extend the time window.

## Vertical absorption with a coordinate-dependent dipole

For an initial stationary nuclear state $\chi_i$ of energy $E_i$, prepare $\phi_c(x)=\mu_{ci}(x)\chi_i(x)$ in one polarization. Preserve the dipole norm. The [time-correlation formulation](https://doi.org/10.1246/bcsj.65.1703) obtains the transition strengths from $C_n=e^{iE_i n\Delta}\langle\phi|U(n\Delta)|\phi\rangle$. The final Hamiltonian can be anharmonic and couple several electronic states. The initial and final energies must use one common zero.

```cpp
#include <molecular_science/quantum_dynamics/photoexcitation.hpp>
#include <iostream>
#include <numeric>

int main() {
  using namespace molecular_science::quantum_dynamics::packet;
  constexpr double w = .008, mass = 1000., origin = .08;
  const double scale = std::sqrt(mass*w);
  Grid g({{128, -6., 12./128, mass}});
  Hamiltonian final(g, 1, [&](const Coordinates& q) {
    Matrix v(1);
    v(0,0) = origin + .5*w*std::pow(scale*q[0] - 1.2, 2);
    return v;
  });
  const auto initial = gaussian(g, {{0., std::sqrt(.5)/scale, 0.}});
  const auto phi = excite(g, initial[0], 1, [&](const Coordinates& q) {
    return Channel{.7 + .28*scale*q[0]};
  });
  const double dt = 2*std::numbers::pi/(1024*w);
  const DipoleCorrelation c(SplitOperator(final, {dt, 4}), phi, .5*w, 1023);
  for (int n = 0; n < 4; ++n)
    std::cout << n << "  " << w*c.density(origin+n*w) << '\n';
  const auto spectrum = c.profile(4096, .0015);
  const auto& s = spectrum.strength_density;
  std::cout << "Integrated strength  "
            << spectrum.spacing_hartree*std::accumulate(s.begin(), s.end(), 0.) << '\n';
}
```

With $L$ samples including zero, `density` evaluates

$$
S(E)=\frac{\Delta}{2\pi}\left[
 C_0+2\sum_{n=1}^{L-1}
 \left(1-\frac nL\right)e^{-(\sigma n\Delta)^2/2}
 \operatorname{Re}\left(C_n e^{iEn\Delta}\right)
 \right].
$$

The triangular lag weights give the Fejér kernel. Each unitary eigenphase contributes a finite geometric sum in amplitude, squared and divided by $L$, so this profile is nonnegative up to roundoff. The optional Gaussian standard deviation $\sigma$ in hartree broadens the periodic spectrum. `profile(bins, sigma)` uses the inverse FFT of the conjugate extension with at least $2L-1$ bins. Padding adds interpolation. Longer propagation improves resolution. The correlation requires a positive step, uniform samples including the endpoint and **no absorber**. The profile spans a full Nyquist interval centered at zero, including negative frequencies. Energy spacing times the sum of the density equals $C_0$.

In this example the dimensionless coordinate has ground-state variance $1/2$, giving integrated strength $0.7^2+0.28^2/2=0.5292$ in squared atomic dipole units. There are exactly 1024 samples per vibrational period with the repeated endpoint omitted. The unbroadened kernel has zeros at all nonzero harmonic spacings within one Fourier period. Consequently $wS(E_n)$ estimates each resolved line strength directly here. For incommensurate lines or a different window use the profile in $e^2a_0^2$ per hartree and account for peak overlap. Converting to an oscillator strength or cross section requires additional energy and polarization factors. Temperature, orientation and initial-state averaging are caller choices.

## Reproducing the checks

From the repository root, with the foundation submodules initialized, run

```sh
cmake -S domains/molecular-science -B build/molecules -DCMAKE_BUILD_TYPE=Release
cmake --build build/molecules --target check_molecular_science_wavepackets
ctest --test-dir build/molecules -V -R '^check_molecular_science_wavepackets$'
```

The [C++ checks](tests/check_wavepackets.cpp) use fixed numerical references. The optional [independent reference script](tests/fixtures/wavepackets.py) prints them with NumPy and SciPy. Run `python3 domains/molecular-science/quantum_dynamics/tests/fixtures/wavepackets.py`. No observational datasets or Python dependencies are needed by the C++ target.

| Experiment | Reference and diagnostic |
|---|---|
| Coherent propagation | Assemble a dense 105 × 105 Hamiltonian from explicit Fourier matrices on a 7 × 5 grid, two different masses and three complex coupled surfaces. Diagonalize the whole matrix and propagate to time 1.2. The exact grid overlap is $0.597820683157-0.548556601462i$. Halving the time step reduces the overlap error about fourfold at order 2 and sixteenfold at order 4. Additional tests reverse time and change the constant phase of one basis vector. |
| Scalar tunneling | For $m=1$ and $V=2\,\mathrm{sech}^2 x$, the [Eckart result, Eq. 5.62](https://arxiv.org/pdf/quant-ph/9910051#page=17) is $T(E)=a^2/(a^2+b^2)$ with $a=\sinh(\pi\sqrt{2E})$ and $b=\cosh(\pi\sqrt{15}/2)$. Integrating $T(p^2/2)$ against the Gaussian momentum density for $p_0=2$ and $\sigma_x=2.5$ gives 0.5756449512. At step 0.02, the computed right capture is 0.5756323. Evaluating at the central momentum alone gives about 0.59845. |
| Coupled scattering | Integrate the stationary equations $\psi''=2m(V-EI)\psi$ with DOP853 for a full fundamental matrix. Match unit-flux plane waves at ±16 bohr, then repeat at ±13 with a different tolerance. The C++ comparison checks complex reflection and transmission for both channels at 0.022, 0.026 and 0.030 hartree. The largest absolute transmission probability error is below $3.1\times10^{-6}$. This reference uses open channels. Long evanescent regions would make a transfer matrix ill-conditioned. |
| Spectroscopy | The independent [Franck–Condon and Herzberg–Teller recurrence](../spectra/vibronic.md) gives the first eight harmonic line strengths for the linear dipole in the example. The largest absolute difference was $3.4\times10^{-12}$. Tests also compare direct frequencies with the FFT and check full-period area after broadening. |
| Failure controls | A deliberately short scattering run leaves over 90% of the packet inside with a large closure error. Other tests cover weak incident spectra, forbidden detector positions, a band crossing the degeneracy, orthogonal loop links, incompatible dimensions, unresolved momenta and non-Hermitian potentials. |

These comparisons validate numerical conventions for the stated finite models. They do not establish accuracy for a fitted molecular surface. For the scalar barrier the test grid spans $[-80,80)$ with 512 points, packet center −36, absorbing widths 28, height 4 and power 4. The final time is 144. Refinement through steps 0.08, 0.04 and 0.02 shows quadratic convergence of the transmitted probability. The coupled collision also compares 1024 and 2048 points at fixed box length. Weak reflected amplitudes can require a finer mesh than dominant outgoing populations.

## Choosing a larger model

- A stationary coupled-channel calculation is efficient when only a few collision energies matter. Wavepacket and [Chebyshev methods](https://doi.org/10.1039/9781782620198-00115) can reuse one preparation over a band of energies. Long-lived resonances increase the required propagation time.
- [Surface hopping](https://doi.org/10.1063/1.459170) follows classical nuclear trajectories with electronic transitions. It makes larger ensembles practical. Interference, tunneling and loss of coherence deserve separate benchmarks when choosing a trajectory approximation.
- [Multiconfiguration time-dependent Hartree](https://www.pci.uni-heidelberg.de/tc/usr/mctdh/) uses adaptive single-particle functions. Its usefulness depends on the number of functions needed per mode and the representation of the Hamiltonian. A [2026 preprint on geometric quantum dynamics](https://arxiv.org/abs/2601.16913) explores local diabatic representations and tensor networks, including a 24-mode pyrazine model. Compare rank convergence as well as grid and time-step convergence.
- Two 2026 preprints explore Gaussian approximations. [Bocchi, Zeng and Ceotto](https://arxiv.org/abs/2607.09592) evolve coupled Gaussians on separate diabatic surfaces. [Vaníček](https://arxiv.org/abs/2607.10847) develops thawed Gaussian Ehrenfest dynamics. Packet splitting, nodes and long-time recurrences are useful tests of a restricted Gaussian representation.

The grid implementation offers small reference problems for these alternatives. Extending it to a particular molecule requires a validated Hamiltonian, masses, initial state and observable specific to that molecule.
