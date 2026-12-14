---
id: TC-3
title: Too fine to print
verifies: [C5]
---

Qt Test.

**Given** a printer with a 0.4 mm nozzle.

**When** M3 (pitch 0.5) and then M8 (pitch 1.25) are set to Modelled.

**Then** the warning is shown for M3 and not for M8.
