**Requirement.** Renaming a parameter changes its name everywhere it is used. Deleting one that nothing uses simply removes it.

If it is in use, HackCAD asks: "wall is used in 10 places. What should replace it?" The first choice puts its present value there as a plain number, so no size changes. The other puts another parameter of the same kind in its place. The places are listed, and clicking one shows it. A replacement that would cause a loop is refused. Deleting and replacing together are one undo step.

**Rationale.** SRC-15 and SRC-18 ask for the question. The plain number comes first because it is the choice that cannot change the model.

**Verification.** A parameter with three uses is renamed, replaced by its value and replaced by another parameter; the formulas and sizes are compared.

- TC-1 (GoogleTest): Rename.
- TC-2 (GoogleTest): Replace by its value.
- TC-3 (GoogleTest): Replace by another parameter.
- TC-4 (Qt Test): The question.
