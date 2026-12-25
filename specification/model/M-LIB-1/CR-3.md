---
id: M-LIB-1.CR-3
target: M-LIB-1
kind: revision
version: pending
date: 2026-12-25
issue: "#66"
summary: "as built (#66): parts of a length with ends that move, repeated cuts, counts and the process cut; the holes of a rail; the datasheet reminder also for parts cut to length"
from: 1c7d84214c8a
to: 9d839bf19af8
---

## Clauses

@ F7 edit
~ connectors: list<Connector> — named frames of kind axis or seat, each with a point and a direction in the part's [-frame-]{+frame; the point is numbers, or formulas of the settings for one that moves with a length, except for a seat+}
@ F8 edit
~ footprint: list<Cut> · optional — cylinders and cones, in formulas of the settings, cut into the [-host-]{+host, each once or as many times as a setting says, one step after the other+}
@ F9 edit
~ metadata: map — dimension source, standard, tags, BOM name, supplier part, owner, licence, [-and -]whether it is [-bought-]{+bought, and its process: print or cut+}
@ F14 insert after F13
+ counts: map · optional — settings that are worked out as whole numbers: how many fit on a length, one every so far, and at least one

## Files

(none)
