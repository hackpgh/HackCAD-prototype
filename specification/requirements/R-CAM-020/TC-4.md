---
id: TC-4
title: Too short
verifies: [C5]
---

**Runner.** GoogleTest (core)

**Given** a 20 mm deep pocket with a tool of 15 mm cutting length, and one whose holder is 18 mm above the tip beside a 30 mm wall.

**When** both are simulated.

**Then** each is reported as "too short" with the missing length.
