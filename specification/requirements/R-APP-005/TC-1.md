---
id: TC-1
title: Small changes make small differences
verifies: [C1]
---

GoogleTest, core.

**Given** a project with 10 features, saved twice without a change, then saved after feature 5's distance goes from 10 to 12.
**When** the three `document.json` texts are compared.
**Then** the first two are identical, and the third differs only in lines inside feature 5's entry.
