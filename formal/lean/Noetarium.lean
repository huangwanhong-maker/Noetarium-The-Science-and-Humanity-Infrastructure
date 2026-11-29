import Noetarium.Kernel.Verdict
import Noetarium.Logic.Sequent
import Noetarium.Category.Factorization
import Noetarium.Category.Sheaf
import Noetarium.Category.Procedural
import Noetarium.Category.AlgebraicSpaces
import Noetarium.Category.Diagram
import Noetarium.Semantics.MetaTree
import Noetarium.Semantics.Framework

/-!
# Noetarium Formal Verification Library (Lean 4)

Root module of the Noetarium Lean 4 library over Mathlib.
Imports every verified kernel, logic, categorical, algebraic-space, and
space-agnostic semantic reasoning module.
-/

namespace Noetarium

/-- Library version identifier matching the Noetarium Lean workspace. -/
def libraryVersion : String := "0.1.0"

end Noetarium
