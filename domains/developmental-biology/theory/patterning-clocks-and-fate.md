# Morphogen Gradients, Turing Patterning, Segmentation Clocks & Waddington Fate

*Theory note for [`domains/developmental-biology`](../README.md) (`patterning`, `clocks`, `fate`). Verified numerically by three C++20 check suites and algebraically in [`formal/lean/Noetarium/Emergence/PatternIsostasyAndEcologyLaws.lean`](../../../formal/lean/Noetarium/Emergence/PatternIsostasyAndEcologyLaws.lean) (`D01`–`D06`).*

## 1. Synthesis–Diffusion–Decay Gradients & Turing Instability (`patterning`)

A morphogen secreted at $x = 0$ with flux $j_0$, diffusivity $D$, and linear decay $k$ forms the steady exponential profile $c(x) = \frac{j_0}{\sqrt{Dk}} e^{-x/\lambda}$ with characteristic decay length $\lambda = \sqrt{D/k}$. French Flag thresholds $c(x_{\text{th}}) = \theta$ sit at $x_{\text{th}} = \lambda \ln(c_0/\theta)$ with positional precision $\sigma_x = \lambda (\sigma_c/c)$ (`D05`).

In Gierer–Meinhardt activator–inhibitor kinetics with homogeneous equilibrium Jacobian $J = \begin{pmatrix} a_u & a_v \\ b_u & b_v \end{pmatrix}$ ($\mathrm{tr}(J) < 0$, $\det(J) > 0$), diffusion-driven Turing instability requires $D_v a_u + D_u b_v > 2\sqrt{D_u D_v \det(J)}$. Equal diffusivity ($D_u = D_v$, `D01`) and pure self-inhibition ($a_u, b_v \le 0$, `D02`) strictly prohibit pattern emergence; differential diffusivity ($D_v \gg D_u$, `D03`) selects a finite unstable band around wavenumber $k_c$, yielding spontaneous periodic morphogen stripes in 1D finite-difference PDE runs.

## 2. Delayed Segmentation Clock & Clock-and-Wavefront (`clocks`)

Autorepression of Hes7/Her1 mRNA and protein with discrete transcriptional and translational delays $(\tau_m, \tau_p)$ sustains limit-cycle somite oscillations above critical delay $\tau_c$, collapsing to steady state at $\tau = 0$. Sweeping a maturation wavefront at speed $v_{\text{wf}}$ freezes somites of exact length $S = v_{\text{wf}} T_{\text{clock}}$ (`D04`), while Delta–Notch Kuramoto coupling synchronizes heterogeneous presomitic mesoderm oscillators from $R < 0.2$ to $R > 0.9$.

## 3. Waddington Epigenetic Landscape (`fate`)

Coupling `cell_biology::regulation::ToggleParams` directly to an asymmetric morphogen bias field $s$ and Euler–Maruyama transcriptional noise $\sigma$ quantifies canalized binary lineage commitment across progenitor ensembles (`D06`).
