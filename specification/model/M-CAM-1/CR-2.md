---
id: M-CAM-1.CR-2
target: M-CAM-1
kind: correction
version: pending
date: 2026-12-28
issue: "#90"
summary: "as built (#90): jobs with the machine by ID and name, the body that is cut and one zero read in each setup; the setup list in the properties panel with buttons for the job; the sources of the Shapeoko's values, and what is still to be compared with the machine"
from: 61633a86cb96
to: 5249040ea087
---

## Clauses

@ F4 replace
- maxFeed: map — highest feed per axis
+ maxFeed: map — highest feed in X/Y and in Z, in mm/min, for one that is known
@ F6 replace
- toolChange: enum — midjob, pause or filepertool
+ fileMode: enum — setup or bit: one file for each setup with a pause for each bit, or one file for each bit
@ F9 replace
- post: string — dialect template, generic RS-274 by default
+ template: map — the dialect: its name, the extension of its files, and the blocks start, end, spindle start, spindle stop, bit change and probe with their placeholders
@ F10 replace
- source: enum — builtin, space or user
+ owner: enum — builtin, space or member; worked out from where the file lies, never read from it
@ F11 edit
~ [-spindleControl:-]{+spindle.control:+} enum — gcode or hand: who starts and stops the spindle
@ F16 edit
~ [-origin:-]{+origins:+} map — per value: measured, published or not [-set-]{+set, with the source, its link and the date it was checked+}
@ F17 insert after F16
+ airCut: enum · optional — outstanding or confirmed; empty for a machine that needs none

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 A CNC machine in the space: how far it travels, how fast, how it changes tools and which G-code it reads (SRC-15#p55-57). Travel can be unknown; then the machine can be chosen for planning but not posted to. Some machines change tools inside a job and re-measure Z with a bitsetter.
+
+Whether a machine is ready is not a field: it is worked out from the others each time (R-CAM-004). All sizes are in mm and feeds in mm/min, whatever units the machine reads.
```
