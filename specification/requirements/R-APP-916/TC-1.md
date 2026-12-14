---
id: TC-1
title: Project and outline of a new document
verifies: [C1, C2]
---

GoogleTest on the public header.

**Given** a new 3D print project named `bit-bins` with the tool sets Motion and Electronics, and one with an extrude.
**When** `hc_query` is called with `project` and with `outline`.
**Then** `project` names type `print3d`, the name, units `mm` and the tool sets; `outline` lists no parts for the first and the extruded part with its feature for the second; both texts validate against the schema.
