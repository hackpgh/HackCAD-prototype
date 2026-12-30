---
id: TC-3
title: Every body takes the mode
verifies: [C6]
---

**Runner.** Qt Test (shell). Sections, joints and machined faces are covered by tests/shell/viewport_display_test.cpp, assembly_joints_test.cpp and viewport_machined_test.cpp; the rest has no test yet (#408).

**Given** a project with placed parts, a folded sub-assembly, variants and a circuit board with parts, a sketch and a reference picture.

**When** each mode is chosen, also in the exploded view.

**Then** every body is drawn in that mode, and the grid, sketches, reference pictures, marks, labels, flat pages and history pictures look as before.
