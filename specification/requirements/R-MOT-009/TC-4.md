---
id: TC-4
title: Complete or not at all
verifies: [C7, C8]
---

**Runner.** GoogleTest (core)

**Given** a study with three contacts, and one that is cancelled half way.

**When** the complete list is asked for.

**Then** the first lists three, and the second reads "not checked".
