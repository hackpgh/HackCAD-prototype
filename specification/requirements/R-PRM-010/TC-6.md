---
id: TC-6
title: The values are kept in the project
verifies: [C6, C9]
---

Framework: GoogleTest.

**Given** fit_w = 20 + printer.slip with P1 chosen and then removed, and a part with a stock.

**When** the project is saved and opened again.

**Then** the stock has the same values, and fit_w still has the error "No printer is chosen" and keeps 20.2.
