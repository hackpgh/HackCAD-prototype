---
id: M-LIB-1.CR-1
target: M-LIB-1
kind: correction
version: 0.20.11
date: 2026-12-21
issue: "#55"
summary: "as built (#55): details are a page of the rail with the source as plain text; cards show the middle size; shelves follow the chosen tool set; the file's shelf, origin, connectors, footprint cuts, metadata, format and name as read; the C API; test cases as run (NEMA 17 from a member folder, the insert's footprint, no network watch, the kept template)"
from: 6365743b5a66
to: bff4c943d3e0
---

## Clauses

@ F3 edit
~ [-category:-]{+shelf:+} string — [-shelf,-]{+the ID of a shelf of the catalogue,+} such as [-Fasteners-]{+hardware+} or [-Boards-]{+motion+}
@ F4 edit
~ origin: enum — builtin, [-space-]{+space, user,+} or [-user-]{+project for the copy a project keeps+}
@ F6 edit
~ sizes: list<Row> · optional — named sizes such as M3 × [-8-]{+8, each a formula for some of the open settings+}
@ F7 replace
- connectors: list<Connector> — named frames: shaft axis, mounting holes, bottom face, ports
+ connectors: list<Connector> — named frames of kind axis or seat, each with a point and a direction in the part's frame
@ F8 edit
~ footprint: [-list<Feature>-]{+list<Cut>+} · optional — [-holes, pockets-]{+cylinders+} and [-bosses made-]{+cones,+} in{+ formulas of the settings, cut into+} the host
@ F9 edit
~ metadata: map — dimension source,{+ standard,+} tags, BOM name, supplier part, [-owner-]{+owner, licence,+} and [-licence-]{+whether it is bought+}
@ F11 insert after F10
+ format: integer — the file format, 1; a newer one is refused
@ F12 insert after F11
+ name: string — what the rail shows

## Files

(none)
