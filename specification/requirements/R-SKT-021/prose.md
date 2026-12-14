**Requirement.** While a sketch is open, the status bar says what is missing, in words: "2 things free: height, position". A position counts as one thing even though it has two directions; when only one is free, it says "horizontal position" or "vertical position". Sizes come before the position. With several shapes the item is named too, as in "Circle 2 diameter". At most three are named, followed by "and 4 more" (the limit of three is assumed).

When nothing is free it reads "Fully defined", and in a clash "Two rules disagree". Clicking the text highlights the free items.

A sketch that is partly free can be used for an extrude or any other feature, with no warning in the way.

**Rationale.** "Width" and "position" are things a member can add. A count of degrees of freedom is not. A partly free sketch is normal while designing, so it must not block the next step.

**Verification.** The sentence is compared for each step from a free to a defined rectangle.

- TC-1 (GoogleTest): From free to defined.
- TC-2 (GoogleTest): Several shapes.
- TC-3 (Qt Test): Click to find them.
- TC-4 (Qt Test): Extrude a free sketch.
