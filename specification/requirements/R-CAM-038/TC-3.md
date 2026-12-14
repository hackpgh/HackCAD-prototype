---
id: TC-3
title: Files per side
verifies: [C8, C9]
---

**Runner.** GoogleTest (core)

**Given** the double-sided board on a Ready test profile with a bitsetter, and on the shipped Genmitsu profile.

**When** both are simulated and posted.

**Then** the first gives two files, each with its bit changes inside; the second simulates and is refused with the missing values.
