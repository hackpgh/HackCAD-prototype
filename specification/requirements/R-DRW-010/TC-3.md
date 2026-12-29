---
id: TC-3
title: A marked face without a symbol
verifies: [C6, C7]
---

GoogleTest and Qt Test.

**Given** a plate with its bottom and its top marked as machined, and a sheet with a top view only,
**when** the test starts the tool Finish symbol, then makes the same sheet with a front view,
**then** the first sheet has no symbol and the hint bar counts the marked faces without one; the second has the symbols and the small text "Finish symbols: ISO 1302:2002, Ra in µm".
