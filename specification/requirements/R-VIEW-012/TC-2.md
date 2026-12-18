---
id: TC-2
title: Units and copying
verifies: [C4, C5]
---

Qt Test, shell.

**Given** a project in inches whose dimensions show three decimals, and two faces 25.4 mm apart.
**When** they are measured and "Copy" is clicked.
**Then** the panel shows 1.000 in, as a dimension between the same faces would, and the clipboard holds "1.000 in".

Test: `viewport_measure_test` `inchesAndCopy`.
