**Requirement.** While a shape is drawn, HackCAD adds the rules the member most likely means:

- A line within 3° of level or upright becomes horizontal or vertical.
- A point within 8 pixels of another point joins it. Failing that, it takes the middle of a line, or lies on a curve.
- An arc that continues a line becomes tangent to it.
- A line that meets another within 3° of parallel or square takes that rule, if it is not already level or upright.

Each rule's mark shows faintly during the drawing. Holding Alt turns all this off, except for the joins that hold the new shape together. A rule that is already implied, or that would clash, is never added. The 3° and the 8 pixels are assumed values; the sources say "drawn nearly flat".

**Rationale.** Most rules in a good sketch are the obvious ones. Adding them automatically, and visibly, removes work without hiding anything.

**Verification.** Lines at 2.9° and 3.1° are drawn, with and without Alt, and the rules that were added are compared.

- TC-1 (Qt Test): Nearly level.
- TC-2 (Qt Test): Alt draws as is.
- TC-3 (GoogleTest): Order of preference.
- TC-4 (GoogleTest): Tangent and square.
- TC-5 (GoogleTest): Nothing redundant.
