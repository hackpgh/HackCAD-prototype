**Requirement.** Right-click a size and choose Make parameter. A name is suggested from its label, so "Corner radius" becomes corner_radius, with _2 added if that exists. The parameter takes over the size's value or formula and nothing moves.

Select several sizes that are equal and choose Use one parameter: from then on one name drives them all. If they are not equal, the command is grey and says which values differ. Each is one undo step.

**Rationale.** Members often notice only afterwards that a number returns. SRC-18 lists these two ways under "something you notice you'll reuse" and "tidying up after the fact".

**Verification.** One dimension and then three equal ones are turned into parameters, and the model's volume does not change.

- TC-1 (Qt Test): From a label.
- TC-2 (GoogleTest): A formula moves along.
- TC-3 (Qt Test): Three equal holes.
- TC-4 (Qt Test): Not equal.
