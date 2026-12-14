**Requirement.** Any length field accepts a value in any unit: `25mm`, `2.5 cm`, `0.75"`, `1 3/8in`, `1'`. Letter case and the space before the unit do not matter. Without a unit, the project's unit applies. `3/8`, `1 3/8` and `1-3/8` are fractions and mixed numbers. With spaces around the minus sign, `1 - 3/8` is a subtraction and belongs to expressions (F-PRM-1). That distinction is assumed, because the sources show `1-3/8` as a size and also allow formulas. A decimal comma is accepted, but text using both signs is refused. Conversion is exact (1 in = 25.4 mm) and the result is not rounded. Unreadable text is refused with a reason that quotes the problem, and the old value stays.

This requirement covers single values. Formulas and parameter names belong to the parameter engine.

**Rationale.** Datasheets are in millimetres and lumber is in inches. Members should type what they read.

**Verification.** GoogleTest with a table of inputs.
