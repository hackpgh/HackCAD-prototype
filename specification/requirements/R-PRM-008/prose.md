**Requirement.** A number that comes from a parameter never hides it. It is shown in purple with the name and the value, such as wall = 2 or r_corner = R12; a formula shows its text with the result. Rest the pointer on it for half a second (an assumed time) to see where else the parameter is used, and click a use to go there. Uses include sketch sizes, feature values, conditions, variant columns and other formulas.

The purple keeps a contrast of at least 4.5:1 in every theme, and a screen reader says "from parameter wall".

Double-clicking a purple value edits the parameter itself, so every use changes. The menu also offers to change the formula of just this field.

**Rationale.** "You never have to open the Parameters panel to know what a sketch measures" (SRC-18). Seeing the uses before a change answers "what else will move?".

**Verification.** A parameter with five kinds of uses is queried, and its purple values are read in a sketch, a panel and a table.

- TC-1 (GoogleTest): Every kind of use.
- TC-2 (Qt Test): Purple labels.
- TC-3 (Qt Test): Hover and go.
- TC-4 (Qt Test): Change all or just this.
