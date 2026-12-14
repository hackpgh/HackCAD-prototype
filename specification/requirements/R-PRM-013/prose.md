**Requirement.** The last row in every feature's panel is Condition. It reads Always until something else is chosen: magnets = yes, magnets = no, and so on for each yes/no parameter, or New yes/no parameter. Right-click a feature and choose Only when to go straight to it. The model previews the choice.

A feature that is off stays in its place in the history and the tree, in grey. Hovering it says "Off: only when magnets = yes", and one that was suppressed by hand says that instead. A feature can be edited while it is off; the panel then says "Off at the moment".

**Rationale.** UF-68 asks for the same row on every feature, and for the condition on hover, because members wondered where a hidden feature had gone.

**Verification.** Every registered feature type's panel is opened and checked for the row.

- TC-1 (Qt Test): On every panel.
- TC-2 (Qt Test): SRC-25, step 11.
- TC-3 (Qt Test): Edit while off.
