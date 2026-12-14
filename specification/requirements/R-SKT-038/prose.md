**Requirement.** The Sketches tab, beside the model tree, shows a card for every sketch in the project: its picture, its name, the part it is in and how often it is used. Solids built from it, linked copies and references all count as uses. Sketches can be tagged, and the list can be narrowed by part, by tag and by used or not used, also combined.

Double-clicking a card opens the sketch. The picture is the sketch seen straight on, at the size of the history's step pictures (160 × 110 px), and is redrawn only when the sketch changes. An empty list says how to begin.

**Rationale.** UF-87. Members recognise a shape faster than the name "Sketch 7", so the picture comes first. The use count warns that a change will have consequences.

**Verification.** In a project of five sketches in two parts, the cards, the counts and each filter's result are read.

- TC-1 (Qt Test): Five sketches in two parts.
- TC-2 (Qt Test): Filters combine.
- TC-3 (GoogleTest): Pictures only when needed.
- TC-4 (Qt Test): Open, and an empty project.
