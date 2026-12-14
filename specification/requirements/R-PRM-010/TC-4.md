---
id: TC-4
title: No printer, no stock
verifies: [C6]
---

Framework: GoogleTest.

**Given** fit_w = 20 + printer.slip with P1 chosen.

**When** the printer is removed from the project; a part without stock uses stock.thickness.

**Then** fit_w has the error "No printer is chosen" and keeps 20.2; the second has "This part has no stock".
