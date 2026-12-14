---
id: TC-3
title: What the part remembers
verifies: [C5, C6]
---

GoogleTest.

**Given** a Machining project and a size 5 × 45 mm added by the space,
**when** a part is made from it in brass 360, saved and reopened without the library,
**then** the part has the process cnc, brass 360, `stock.thickness` = 5 mm and `stock.width` = 45 mm.
