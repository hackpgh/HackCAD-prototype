---
id: TC-4
title: A selected sketch keeps the tools that make it a part
verifies: [C3, C7]
---

Framework: Qt Test (sketch_tools_test aSelectedSketchCanBeMadeAPart).

**Given** a new project of each of the four types with one part and only a sketch on the Top plane: a 100 × 60 mm rectangle with four circles inside it.

**When** the sketch is selected, as the model tree, the Sketches tab or a click on its drawing selects it.

**Then** Extrude (named Extrude, not Push-pull), Revolve, Sweep and Loft are enabled and among the tools the toolbar offers, in every type.
