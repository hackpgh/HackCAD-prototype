---
id: TC-2
title: Dividers
verifies: [C3, C4]
---

GoogleTest.

**Given** a bin 81.1 mm wide inside and a 1.2 mm divider.

**When** Fit evenly is used with dividers = 1, 2 and 0.

**Then** the compartments are 39.95 mm wide, then three of 26.233 mm (± 0.001), then one of 81.1 mm with the step built and no error.

Test: `pattern_test` `fit_evenly`.
