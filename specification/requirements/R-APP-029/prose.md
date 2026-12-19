**Requirement.** The Properties panel shows a Name field for the one selected part, sketch or step, and the open sketch's panel has it above its constraints. Editing it renames with the rules of R-APP-028.

**Rationale.** Testers looked for the name in the sketch's properties beside its rules (SRC-41). Leaving the field keeps a valid name, as other fields of the panel do, so a name is not lost by clicking into the view.

**Verification.** Qt Test on the panel with the model tree beside it.

**As built (#264).** A part counts as selected (C1) when its row alone is chosen in the model tree; a click on a body in the view or on a step row selects that step, so the field then names the step. While a tool is on, the panel shows the tool's fields and no Name field. The field stands above the panel's heading, which still names the selection, and above the Corners panel of an open sketch. When a refused or empty name is left, the old name comes back and the reason stays under the field until something is typed.
