---
id: TC-2
title: Fix fit
verifies: [C5]
---

GoogleTest.

**Given** the short shelf, once with a typed length and once with the length `shelf_l`,
**when** Fix fit runs,
**then** the first gets 1/16 in longer, reports nothing, and one Undo restores it; the second is refused, naming `shelf_l`.
