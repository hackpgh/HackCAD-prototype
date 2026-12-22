---
id: A-LIB-1.CR-1
target: A-LIB-1
kind: correction
version: 0.20.11
date: 2026-12-21
issue: "#55"
summary: "as built (#55): details are a page of the rail with the source as plain text; cards show the middle size; shelves follow the chosen tool set; the file's shelf, origin, connectors, footprint cuts, metadata, format and name as read; the C API; test cases as run (NEMA 17 from a member folder, the insert's footprint, no network watch, the kept template)"
from: 286d9f33f465
to: 286411972ba5
---

## Clauses

@ P1 edit
~ provides: search and shelves — items by name, [-tag,-]{+size,+} [-category-]{+tag+} and [-project-]{+standard,+} [-type-]{+in the order of the shelves shown, through `hc_search_library`+}
@ P3 edit
~ provides: connectors — named frames for snapping and joint [-suggestions-]{+suggestions, and `hc_library_details` with sizes, settings and source+}
@ P7 insert after P3
+ provides: `hc_load_library` — the built-in parts, then those of the space's and the member's library folders, with the refused files named
@ P8 insert after P7
+ provides: `hc_library_mesh` — a part at one of its sizes as triangles, for its picture

## Files

(none)
