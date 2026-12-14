---
id: TC-6
title: Out of travel
verifies: [C7]
---

**Runner.** GoogleTest (core)

**Given** a machine with 838 mm of X travel and a job that spans 838.5 mm including its lead-in, and then one that needs 80 mm in Z on a 76 mm machine.

**When** both are simulated.

**Then** each is reported with its axis, the needed distance and the travel.
