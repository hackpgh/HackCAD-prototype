---
id: M-LIB-1.CR-5
target: M-LIB-1
kind: correction
version: pending
date: 2026-12-28
issue: "#83"
summary: "as built (#83): footprint with a rounded recess, the screw of a router base, parts without sizes"
from: 8cc25c665b39
to: 5eb9e7deb0e5
---

## Clauses

@ F6 edit
~ sizes: list<Row> · optional — named sizes such as M3 × 8, each a formula for some of the open [-settings-]{+settings; a part that comes in one size has none+}
@ F8 edit
~ footprint: list<Cut> · optional — [-cylinders-]{+cylinders, cones+} and [-cones,-]{+rounded recesses (width, length, corner radius),+} in formulas of the settings, cut into the host, each once or as many times as a setting says, one step after the other
@ F9 edit
~ metadata: map — dimension source, standard, tags, BOM name, supplier part, owner, licence, whether it is bought, [-and -]its process: print or [-cut-]{+cut, and the screw of a router base+}

## Files

(none)
