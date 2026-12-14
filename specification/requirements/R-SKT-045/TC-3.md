---
id: TC-3
title: The named fits
verifies: [C4]
---

Framework: Qt Test.

**Given** a printer profile with printer.slip = 0.2 and printer.press = 0.

**When** Slip and then Press are chosen, and then 0.35 is typed.

**Then** the number beside the fit reads 0.2, 0 and 0.35 per side, and the cut follows each.
