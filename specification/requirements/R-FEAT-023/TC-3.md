---
id: TC-3
title: Machine and no printer
verifies: [C6, C7, C8]
---

GoogleTest and Qt Test.

**Given** an aluminium part on a machine whose profile has a slip gap of 0.05 mm, and a project without a printer.

**When** a Ø10 slip hole is made in each.

**Then** the first is Ø10.1; the second is Ø10.4 and the panel reads "Built-in default · Choose a printer" and "Ø10 + 0.2 per side = Ø10.4".
