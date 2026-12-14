**Requirement.** Each rule has a small mark beside what it belongs to: ● coincident, — horizontal, | vertical, ∥ parallel, ⊥ perpendicular, ◠ tangent, = equal, ↔ symmetric, △ midpoint, ◎ concentric, ═ collinear, • on curve and 🔒 lock. Members of one equal set share a letter (=A). Hover a mark to see what it ties together, click it to select the rule, and press Delete to remove it.

A busy sketch can be quietened in the hint bar. Show all shows everything, Show dimensions hides the marks, and Show none hides marks and sizes. The eye beside a rule in the list hides just that mark. Hiding never removes a rule, and the marks of a clash are always shown. A hidden mark is saved with the sketch; the choice of filter belongs to the member.

**Rationale.** The marks answer "which rules exist" right where the question comes up. The filter exists because the same marks clutter a finished sketch.

**Verification.** The visible glyph items are counted for each filter, and the sketch is solved with them hidden.

- TC-1 (Qt Test): One mark per rule.
- TC-2 (Qt Test): The three filters.
- TC-3 (Qt Test): Hide one mark.
- TC-4 (Qt Test): Work on the mark itself.
- TC-5 (Qt Test): The filter belongs to the member.
