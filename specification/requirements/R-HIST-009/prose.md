**Requirement.** HackCAD knows for every step which earlier steps it depends on, because it used their sketch, plane, faces, edges or bodies. A step can be dragged to any place that respects this. A place that does not is shown in red, and the hint bar says why: "Fillet 2 needs an edge made by Extrude 1". Suppressing a step switches it off without losing anything; steps that depend on it then fail with the reason "Extrude 1 is suppressed" until it is switched on again. Several selected steps are moved or suppressed together. Each action is one undo step. Suppressed steps are grey and struck through, and hovering a step marks those that depend on it.

**Rationale.** Members experiment by switching steps off, which is also the fallback when a step cannot be repaired (SRC-16#p14). Refusing an impossible order with its reason is friendlier than a row of red steps.

**Verification.** All pairs of a small part are tried against the known dependencies.
