---
id: TC-3
title: Real parts and readable exports
verifies: [C4, C5]
---

**Given** the finished projects and the files exported by the nine runs.
**When** a check lists the bodies marked as stand-in and reads the exported files back.
**Then** there is no stand-in; in `cam-slider` the rail, motor and wheels are library instances; every 3MF has at least one object and the plates the tutorial names; every DXF and SVG has closed outlines; every G-code file stays inside its machine's travel.
