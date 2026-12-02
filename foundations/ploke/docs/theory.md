# Theory of ploke: Operator-Algebraic Dynamics, Topological Algebra, Topologization, and Dynamical Triangulation

*Status: draft (2026-11-29; ADR 0191).* `ploke` (*πλοκή*, weaving/braiding/intertwining) provides a unified, exact finite-dimensional C++20 computational framework connecting four mathematical structures across classical and quantum dynamics: $C^*/W^*$ operator algebras (`ploke::opalg`), braided and homological topological algebras (`ploke::topalg`), topological reconstruction of dynamical systems (`ploke::topologize`), and discrete dynamical triangulation (`ploke::triangulate`). Every lossy reduction emits a `phainein::rep::LossManifest`.

---

## 1. Operator-Algebraic Dynamics (`ploke::opalg`)

Let $\mathcal{A} = M_n(\mathbb{C})$ with $1 \le n \le 24$, represented directly by `physis::quantum::Operator`.

### 1.1 Hermitian Spectral Calculus, $C^*$-Norm, and $K_0$-Projections

For any Hermitian $H = H^\dagger \in M_n(\mathbb{C})$, direct cyclic complex Jacobi rotations eliminate complex off-diagonal pivots $a_{pq} = r e^{i\phi}$ ($r = |a_{pq}| > 0$, $u = e^{i\phi}$) via exact $2 \times 2$ unitary Givens transformations
$$J = \begin{pmatrix} c & s u \\ -s \bar{u} & c \end{pmatrix}, \qquad \tau = \frac{a_{qq} - a_{pp}}{2r}, \qquad t = \frac{\mathrm{sgn}(\tau)}{|\tau| + \sqrt{1 + \tau^2}}, \qquad c = \frac{1}{\sqrt{1 + t^2}}, \quad s = t c,$$
yielding sorted real eigenvalues $\lambda_0 \le \dots \le \lambda_{n-1}$ and a unitary matrix $U$ satisfying $\|U^\dagger U - I\|_F \lesssim 10^{-14}$ and $\|U \Lambda U^\dagger - H\|_F \lesssim 10^{-14}$ without realified degenerate-pair splitting ambiguity.

From this spectral decomposition:
- **Exact $C^*$-norm:** $\|A\|_{C^*} = \sqrt{\lambda_{\max}(A^\dagger A)}$, satisfying the $C^*$-identity $\big|\|A^\dagger A\|_{C^*} - \|A\|_{C^*}^2\big| = 0$ to machine precision.
- **Continuous functional calculus:** $f(H) = U\,\mathrm{diag}(f(\lambda_0), \dots, f(\lambda_{n-1}))\,U^\dagger$ for unitary flows $e^{-iHt}$, Gibbs states $\rho_\beta = e^{-\beta H} / \mathrm{Tr}(e^{-\beta H})$, positive square roots $\sqrt{\rho}$, and modular logarithms $\log\rho$.
- **Spectral projections and $K_0$ class:** $P_{[a,b]} = \sum_{\lambda_k \in [a,b]} |u_k\rangle\langle u_k|$ satisfies $P^\dagger = P = P^2$, and its Murray–von Neumann / $K_0(M_n(\mathbb{C})) \cong \mathbb{Z}$ equivalence class is the exact integer rank $\mathrm{rank}_{K_0}(P) = \mathrm{round}(\mathrm{Re}\,\mathrm{Tr}(P))$.

### 1.2 States & Exact GNS Representation

A normal state $\omega(A) = \mathrm{Tr}(\rho A)$ is specified by a density operator $\rho = \rho^\dagger \ge 0$, $\mathrm{Tr}(\rho) = 1$. It induces the positive-semidefinite GNS sesquilinear form on $M_n(\mathbb{C})$:
$$\langle X, Y \rangle_\omega = \mathrm{Tr}(\rho X^\dagger Y).$$
In the standard matrix-unit basis $\{E_{ab}\}$, the $n^2 \times n^2$ Gram matrix has the exact tensor factorization
$$G_{(a,b),(c,d)} = \mathrm{Tr}(\rho E_{ba} E_{cd}) = \delta_{ac} \rho_{db} = (I_n \otimes \rho^\top)_{(a,b),(c,d)}.$$
If $\rho = \sum_{r=0}^{n-1} p_r |v_r\rangle\langle v_r|$ and $S_+ = \{r : p_r > \varepsilon\}$, the Gelfand left-ideal kernel is $\mathcal{N}_\omega = \{X \in M_n(\mathbb{C}) : \mathrm{Tr}(\rho X^\dagger X) = 0\}$ of complex dimension $n(n - |S_+|)$, and the quotient Hilbert space $\mathcal{H}_\omega = M_n(\mathbb{C}) / \mathcal{N}_\omega$ has dimension $d_{\mathrm{GNS}} = n \cdot \mathrm{rank}(\rho)$ ($n$ for pure states, $n^2$ for faithful states) with orthonormal basis
$$B_{(r,a)} = \frac{1}{\sqrt{p_r}} |e_a\rangle\langle v_r|, \qquad \langle B_{(r,a)}, B_{(s,c)} \rangle_\omega = \delta_{rs}\delta_{ac}.$$
The quotient map $[X]_{(r,a)} = \sqrt{p_r}(X v_r)_a$, cyclic vector $\Omega_\omega = [I]$, and $^*$-representation $\pi_\omega(A)[X] = [AX]$ satisfy the exact GNS fidelity and Parseval identities:
$$\langle \Omega_\omega, \pi_\omega(A)\Omega_\omega \rangle = \mathrm{Tr}(\rho A), \qquad \langle [X], [Y] \rangle_{\mathcal{H}_\omega} = \mathrm{Tr}(\rho X^\dagger Y).$$

### 1.3 Von Neumann ($W^*$) Commutant, Bicommutant, and Center

Given generators $\{G_1, \dots, G_m\} \subset M_n(\mathbb{C})$, closing with $I$ and $G_k^\dagger$ yields a self-adjoint generating set $\{H_\alpha\} \subset \mathrm{Herm}(n)$ via $H_{\mathrm{re}} = \frac{1}{2}(G + G^\dagger)$ and $H_{\mathrm{im}} = \frac{1}{2i}(G - G^\dagger)$. Because any $^*$-subalgebra $A \subseteq M_n(\mathbb{C})$ decomposes as $A = A_{\mathrm{sa}} \oplus i A_{\mathrm{sa}}$ with $\dim_{\mathbb{C}} A = \dim_{\mathbb{R}} A_{\mathrm{sa}}$, the commutant $M'$ is characterized on the $n^2$-dimensional real Hilbert–Schmidt space $\mathrm{Herm}(n)$ by the skew-symmetric real linear equations
$$i [X, H_\alpha] = 0 \qquad \forall \alpha.$$
Streaming Householder QR compression (`calx::linalg::qr`) maintains a triangular factor $R \in \mathbb{R}^{n^2 \times n^2}$ satisfying $\|R x\|_2^2 = \sum_\alpha \|[X, H_\alpha]\|_F^2$ without squaring the condition number, followed by column-pivoted QR on $R^\top$ to extract an orthonormal Hermitian basis of $M'_{\mathrm{sa}}$. Repeating on $M'$ yields the **bicommutant** $M'' = (M')'$ (von Neumann's Bicommutant Theorem), and applying the same commutant to $M' \cup M''$ yields the **center**
$$Z(M) = M'' \cap M' = (M' \cup M'')' \qquad (\text{since } M''' = M').$$
The dimension $\dim_{\mathbb{C}} Z(M)$ counts classical superselection sectors; $M''$ is **Abelian** iff $\dim Z(M) = \dim M''$, a **factor** iff $\dim Z(M) = 1$, and its **non-commutativity index** is
$$\nu(M'') = 1 - \frac{\dim_{\mathbb{C}} Z(M)}{\dim_{\mathbb{C}} M''} \in \left[0,\; 1 - \frac{1}{n^2}\right].$$

### 1.4 Tomita–Takesaki Modular Flow, KMS Equilibrium, and Lindblad $W^*$-Diagnostics

For a faithful density state $\rho > 0$ ($\lambda_{\min}(\rho) > 10^{-12}$), Hamiltonian $H = H^\dagger$, and inverse temperature $\beta > 0$:
- **Von Neumann entropy & quantum relative entropy:** $S(\rho) = -\sum_i \lambda_i \ln \lambda_i$ and
  $$D(\rho \,\|\, \rho_\beta) = \mathrm{Tr}\!\big(\rho(\log\rho - \log\rho_\beta)\big) = -S(\rho) + \beta\,\mathrm{Tr}(\rho H) + \ln Z_\beta \ge 0.$$
- **Tomita–Takesaki modular flow:** the modular Hamiltonian $K_\omega = -\log\rho$ generates the modular automorphism group $\sigma_t^\omega(A) = \rho^{it} A \rho^{-it} = e^{-itK_\omega} A e^{itK_\omega}$, which leaves $\omega$ invariant ($\mathrm{Tr}(\rho \sigma_t^\omega(A)) = \mathrm{Tr}(\rho A)$) and satisfies the universal modular KMS identity $\mathrm{Tr}(\rho A (\rho B \rho^{-1})) = \mathrm{Tr}(\rho B A)$.
- **$(\beta, H)$-KMS thermal equilibrium:** with analytic continuation $\sigma_{i\beta}^H(B) = e^{-\beta H} B e^{\beta H}$, the exact KMS residual
  $$\varepsilon_{\mathrm{KMS}}(A, B) = \big|\mathrm{Tr}\!\big(\rho A \sigma_{i\beta}^H(B)\big) - \mathrm{Tr}(\rho B A)\big|$$
  vanishes for all $A, B \in M_n(\mathbb{C})$ if and only if $[e^{\beta H}\rho, B] = 0$ for all $B$, i.e. $\rho = \rho_\beta$.
- **Open-system GKSL/Lindblad bridge:** invoking `physis::quantum::lindblad` yields the generator $\mathcal{L}$, relaxation gap, stationary state $\rho_\infty$, and propagated state $\rho(t) = e^{\mathcal{L}t}\rho_0$, enabling direct evaluation of entropy $S(\rho)$, purity $\mathrm{Tr}(\rho^2)$, coherence ratio $\|\rho - \mathrm{diag}(\rho)\|_F / \|\rho\|_F$, and KMS detailed-balance breaking on $\rho_\infty$.

### 1.5 Classical-to-$W^*$ Koopman–Perron–Frobenius CPTP Channel Lift

Given a row-stochastic Markov transition matrix $P \in \mathbb{R}^{n\times n}$ ($P_{ij} \ge 0$, $\sum_j P_{ij} = 1$) and coherence deformation parameter $\gamma \in [0, 1]$, define the unitary mixing operator $U(\gamma) = e^{-i\gamma H_{\mathrm{mix}}}$ and Kraus operators
$$K'_{ij} = U(\gamma)\sqrt{P_{ij}}\,|j\rangle\langle i| \qquad (P_{ij} > 0).$$
For every $\gamma \in [0, 1]$, completeness holds identically:
$$\sum_{i,j} (K'_{ij})^\dagger K'_{ij} = \sum_{i,j} P_{ij} |i\rangle\langle j| U(\gamma)^\dagger U(\gamma) |j\rangle\langle i| = \sum_i \left(\sum_j P_{ij}\right) |i\rangle\langle i| = I_n.$$
At $\gamma = 0$, the Schrödinger channel $\mathcal{E}_0(\rho) = \sum K_{ij} \rho K_{ij}^\dagger$ and Heisenberg dual $\mathcal{E}_0^\dagger(A) = \sum K_{ij}^\dagger A K_{ij}$ preserve the Abelian diagonal center $\mathcal{D}_n$ and reproduce exact classical Perron–Frobenius pushforward and Koopman pullback:
$$\mathrm{diag}\!\big(\mathcal{E}_0(\mathrm{diag}(p))\big) = p^\top P, \qquad \mathcal{E}_0^\dagger(\mathrm{diag}(f)) = \mathrm{diag}(Pf).$$
For $\gamma > 0$, unitary post-mixing rotates outputs out of $\mathcal{D}_n$, generating genuine off-diagonal quantum coherence and breaking commutativity with the classical center while remaining strictly CPTP.

---

## 2. Topological Algebra (`ploke::topalg`)

`ploke::topalg` formalizes braided, planar, and homological algebraic invariants intertwining topology and operator algebras:
- **Artin braid groups $B_m$ & representations:** generators $\sigma_1, \dots, \sigma_{m-1}$ obeying far commutativity $\sigma_i \sigma_j = \sigma_j \sigma_i$ ($|i - j| \ge 2$) and the Yang–Baxter / braid relation $\sigma_i \sigma_{i+1} \sigma_i = \sigma_{i+1} \sigma_i \sigma_{i+1}$, represented via Burau, Lawrence–Krammer, and unitary $R$-matrix representations.
- **Temperley–Lieb & Hecke algebras:** generators $e_1, \dots, e_{m-1}$ satisfying $e_i^2 = \delta e_i$, $e_i e_{i\pm 1} e_i = e_i$, and $e_i e_j = e_j e_i$ ($|i - j| \ge 2$), with Markov traces, Kauffman brackets, and Jones-type polynomial link invariants.
- **Algebraic-topological invariants:** cellular chain/cochain complexes, homology/cohomology ranks and torsion, and cup/intersection pairings connecting `morphe::topology` and `kinesis::braids` to operator-algebraic observables in `ploke::opalg`.

---

## 3. Topologizing Dynamical Systems (`ploke::topologize`)

`ploke::topologize` bridges continuous/discrete dynamical evolution and topological data & invariant extraction:
- **State-space & phase-space embeddings:** Takens delay-coordinate reconstruction of classical trajectories (`kinesis::systems`, `tyche::time_series`) and distance metrics (Hilbert–Schmidt, trace, Bures/fidelity) on quantum density-matrix trajectories from `ploke::opalg` / `physis::quantum`.
- **Filtered simplicial complexes & persistent homology:** Vietoris–Rips and sublevel filtrations yielding birth–death persistence diagrams, Betti curves $\beta_k(\epsilon)$, persistence entropy, and bottleneck/Wasserstein stability diagnostics via `morphe::topology`.
- **Dynamical-topological regime markers:** linking topological transitions (loop formation, attractor splitting, Floquet/limit-cycle winding, decoherence collapse) to `phainein::markers` and `phainein::ir::ManifestComplex`.

---

## 4. Dynamical Triangulation (`ploke::triangulate`)

`ploke::triangulate` models evolving discrete geometries and topological spacetime/substrate meshes:
- **Simplicial manifolds & combinatorial moves:** 2D/3D triangulations supporting local ergodic **Pachner moves** ($2\text{--}2$ flip, $1\text{--}3$ / $3\text{--}1$ stellar subdivisions in 2D; $2\text{--}3$, $3\text{--}2$, $1\text{--}4$, $4\text{--}1$ moves in 3D) while maintaining manifold consistency and topological invariants ($\chi$, orientability, boundary structure).
- **Discrete curvature & Regge / CDT actions:** vertex deficit angles $\varepsilon_v = 2\pi - \sum_{t \ni v} \theta_{v,t}$, discrete Gauss–Bonnet verification $\sum_v \varepsilon_v = 2\pi \chi$, cosmological/curvature actions $S_{\mathrm{DT}} = \kappa_d N_d - \kappa_{d-2} N_{d-2}$, and Metropolis–Hastings / Monte Carlo ensemble updates (`calx::random`).
- **Matter–geometry coupling:** coupling operator-algebraic states (`ploke::opalg`), lattice gauge fields (`physis::gauge`), and manifestational 2-complexes (`phainein::ir`, `phainein::field`) onto dynamically evolving triangulated backgrounds.
