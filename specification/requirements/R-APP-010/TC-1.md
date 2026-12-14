---
id: TC-1
title: Accepted forms
verifies: [C1, C2, C3, C4, C5]
---

GoogleTest, core, table-driven.

**Given** a document in inches.
**When** each text is read: `25mm`, `25 MM`, `2.5cm`, `0.025 m`, `0.75"`, `3/4`, `1 3/8in`, `1-3/8`, `1'`, `2`, `0,75in`.
**Then** the results in mm are 25, 25, 25, 25, 19.05, 19.05, 34.925, 34.925, 304.8, 50.8 and 19.05, each within 1e-9. The text `2` in a document in mm gives 2.
