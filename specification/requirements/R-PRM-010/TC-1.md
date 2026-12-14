---
id: TC-1
title: Slip from the printer
verifies: [C1, C3, C4, C8]
---

Framework: GoogleTest.

**Given** the test profiles P1 (slip 0.2, nozzle 0.4) and P2 (slip 0.25), and fit_w = 20 + printer.slip.

**When** P1 is chosen, then P2; then printer.slip is set to 0.3 from the project.

**Then** fit_w is 20.2 and then 20.25; the last is refused with "printer.slip is set in the printer profile P2".
