---
id: TC-3
title: Text on a sheet
verifies: [C6, C7]
---

GoogleTest.

**Given** dimensions with ±0.05, with +0.02 −0.005, and limits, and one made on the sheet,
**when** they are imported and the last gets ±0.1,
**then** the texts are `22 ±0.05`; `22` with `+0.020` over `−0.005`; `22.05` over `21.95`; and the last shows ±0.1 without changing the model.
