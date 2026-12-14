---
id: TC-2
title: Press fit
verifies: [C3]
---

**Runner.** GoogleTest (core)

**Given** a 22 mm bearing in a bore of 21.95 mm with fit_press, and the same bearing in a bore of 21.5 mm with that fit.

**When** each is checked.

**Then** the first is listed as intended; the second is an overlap.
