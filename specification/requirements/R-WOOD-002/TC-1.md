---
id: TC-1
title: Thickness by name
verifies: [C2, C3]
---

GoogleTest.

**Given** a project with birch plywood 3/4 in as project stock, and a part using walnut 4/4 milled to 3/4,
**when** `stock.thickness` is evaluated in the project and inside the part,
**then** it is 0.71 and 0.75 in, and assigning to it is refused.
