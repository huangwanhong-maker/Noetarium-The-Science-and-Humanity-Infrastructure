# Finite certificate identities

[FiniteCertificates.lean](FiniteCertificates.lean) can be checked in isolation using Lean 4.36 and Std. From the repository root run

```sh
root="$PWD/build/lean-certificates"
mkdir -p "$root/Noetarium/Mathematics" "$root/tmp"
export TMPDIR="$root/tmp"
cd formal/lean
lean -DautoImplicit=false -DrelaxedAutoImplicit=false \
  -o "$root/Noetarium/Mathematics/FiniteCertificates.olean" \
  Noetarium/Mathematics/FiniteCertificates.lean
LEAN_PATH="$root" lean Tests/FiniteCertificates.lean
```

The [audit](../../Tests/FiniteCertificates.lean) prints the axiom dependencies of every theorem. The proofs use only standard Lean axioms. The contraction theorem uses none. The module can also be imported directly as `Noetarium.Mathematics.FiniteCertificates`.

| Statement | What it checks | What the caller still establishes |
|---|---|---|
| `combine_vanishes`, `membership_sound`, `elimination` | A finite linear combination of zero generator values vanishes. A concrete elimination identity holds in every commutative ring. | The polynomial witness is an identity and the input point satisfies the equations. |
| `bracket_map`, `local_maps` | Determinant scaling and local maps on two-coordinate simple factors | The transformation is invertible when required. |
| `binary_edge_minor`, `quartet_relations`, `internal_edge` | Necessary edge minors and Fourier equations | Positivity, nonzero denominators and statistical assumptions |
| `contracted_connection`, `antisymmetric_derivative` | Cancellation of a pair of connection terms | Connection, chart and field conventions |
| `boundary_equivalence` | Given chain maps and the homotopy equation, a cycle bounds precisely when its projection bounds. The proof constructs a lifted filling. | Verification of those hypotheses for the particular chain contraction |
| `dyadic_residual` | The integer numerator of a simultaneous residual exists | Spectral estimates and analytic bounds |

The statements are independent of the C++ search programs. They do not formalize floating-point error, the termination of a specific solver, or a general tensor spectral theorem.
