---
id: TC-1
title: Measured values
verifies: [C1, C2, C3]
---

GoogleTest with the table.

**Given** the table with outline, holes and ports of each board version.

**When** each module is evaluated and inserted as a Footprint on a plate.

**Then** all sizes agree within 0.1 mm; modules with holes get standoffs at their holes, the others an edge holder; each has at least one port connector.
