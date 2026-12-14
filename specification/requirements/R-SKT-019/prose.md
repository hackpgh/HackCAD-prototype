**Requirement.** Select some items and press Space: a short list shows only the rules that can apply, with the most likely first. "Most likely" means that the geometry is already closest to it, so two almost parallel lines offer Parallel at the top. Rules already in force are left out.

Which selection suits which rule:

| Rule | Select | Key |
|---|---|---|
| Coincident | 2 points, or a point and a line | Shift+C |
| Horizontal, Vertical | a line, or 2 points | Shift+H, Shift+V |
| Parallel, Perpendicular | 2 lines | Shift+P, Shift+L |
| Collinear | 2 lines | none |
| Tangent | a line and an arc or circle, or 2 arcs or circles | Shift+T |
| Equal | 2 or more lines, or 2 or more arcs or circles | Shift+E |
| Symmetric | 2 points or items, then a line | Shift+S |
| Midpoint | a point and a line | Shift+M |
| Concentric | 2 arcs or circles | Shift+O |
| On curve | a point and a curve | none |
| Lock | a point, or the whole sketch | Shift+K |
| Construction | anything | Shift+X, or X |

In the Constrain menu, rules that do not fit are grey and say what to select. Pressing a key with the wrong items changes nothing, and the hint bar says what is needed.

**Rationale.** The table is SRC-18's. Recognising a rule in a short list is easier than remembering its name, and an ordered list makes the usual answer one key away.

**Verification.** The offered list is compared with the table for each combination of up to three items.

- TC-1 (GoogleTest): The table holds.
- TC-2 (GoogleTest): Likeliest first, none repeated.
- TC-3 (Qt Test): Space and Enter.
- TC-4 (Qt Test): Keys.
- TC-5 (Qt Test): The grey entries explain.
