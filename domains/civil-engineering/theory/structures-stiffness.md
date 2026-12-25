# Structural Mechanics: Direct Stiffness Method and Elastic Stability

## 1. Two-Dimensional Pin-Jointed Trusses (`civil_engineering::structures`)

Each pin-jointed bar element $e = (i, j)$ of length $L_e$, axial rigidity $E_e A_e$, and direction cosines $(c_e, s_e) = (\Delta x / L_e, \Delta y / L_e)$ contributes a symmetric positive-semidefinite $4 \times 4$ stiffness matrix $k_e = \frac{E_e A_e}{L_e} \mathbf{b}_e \mathbf{b}_e^T$ with $\mathbf{b}_e = (-c_e, -s_e, c_e, s_e)^T$. Because $\mathbf{u}^T k_e \mathbf{u} = \frac{E_e A_e}{L_e}(\Delta \ell_e)^2 \ge 0$ (Lean `E16`), rigid-body translations store exact zero strain energy (Lean `E17`).

Assembling $K = \sum_e k_e$, partitioning free versus Dirichlet-constrained degrees of freedom, and solving $K_{ff} u_f = F_f$ yields displacements $u$, support reactions $R = K u - F$, and axial member forces $N_e = \frac{E_e A_e}{L_e} \mathbf{b}_e^T u_e$ for both statically determinate and statically indeterminate trusses. Every converged solution satisfies exact global static equilibrium ($\sum(F_x + R_x) = \sum(F_y + R_y) = \sum(x F_y^{\text{tot}} - y F_x^{\text{tot}}) = 0$) and the exact Clapeyron work–energy identity (Lean `E18`):

$$W_{\text{ext}} = \frac{1}{2} F^T u = \frac{1}{2} u^T K u = \sum_e \frac{N_e^2 L_e}{2 E_e A_e} = U_{\text{strain}}.$$

## 2. Euler–Bernoulli Beams and Column Buckling

A simply-supported elastic beam of span $L$ loaded at position $a \in (0, L)$ by point force $P$ satisfies exact force and moment equilibrium $R_1 = P(L-a)/L$, $R_2 = Pa/L$ (Lean `E19`–`E20`), peak bending moment $M_{\max} = Pa(L-a)/L$, and load-point deflection $\delta(a) = P a^2 (L-a)^2 / (3 E I L)$. Slender columns under axial compression buckle elastically at Euler's critical load $P_{\text{cr}} = \pi^2 E I / (K L)^2$, scaling strictly as $(KL)^{-2}$ across boundary-condition factors $K \in \{0.5, 0.7, 1.0, 2.0\}$ (Lean `E05`).

## References

- Timoshenko, S. P. and Gere, J. M. (1961), *Theory of Elastic Stability*, McGraw-Hill.
- Kassimali, A. (2012), *Matrix Analysis of Structures*, 2nd ed., Cengage Learning.
