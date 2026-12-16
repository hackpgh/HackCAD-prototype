**Requirement.** A rule that is already true because of the others, such as a second horizontal rule on a level line, is not added. A note in the hint bar says so for at least 4 seconds (an assumed time): "Line 1 is horizontal already, so this rule wasn't added". There is nothing to undo, because nothing changed.

A size that the others already fix is kept as a reference in grey brackets, because the member evidently wants to see it.

**Rationale.** Redundant rules are harmless until a later edit, when they turn into baffling clashes. SRC-23 step 7 shows the case of the implied size: the rear height (4.96).

**Verification.** The constraint count and the undo stack are unchanged after an implied rule.

- TC-1 (Qt Test): Horizontal twice.
- TC-2 (GoogleTest): Implied through others.
- TC-3 (GoogleTest): An implied size.
