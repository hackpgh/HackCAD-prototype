---
id: A-KERN-1.CR-2
target: A-KERN-1
kind: correction
version: 0.20.6
date: 2026-12-21
issue: "#53"
summary: "as built (#53): STEP in and out with AP242 or AP214, one Import step per occurrence, meshes and STEP parts as references with a lock, a move dialog and hiding, files read in a process of their own, and the viewer modules that the kernel's STEP module loads"
from: 1278b3c9696d
to: 39384ba52143
---

## Clauses

@ P5 edit
~ provides: STEP read {+(AP203, AP214 and AP242) +}and write [-(AP214-]{+(AP242+} and [-AP242),-]{+AP214),+} and binary shape storage for the cache
@ K4 edit
~ OCCT MUST be linked dynamically on the desktop, and HackCAD MUST NOT [-load-]{+use+} its {+viewer: it includes and links no +}viewer [-modules-]{+module itself, and loads no drawing backend; `TKService`, `TKV3d` and `TKVCAF` are loaded only because the kernel's STEP module links them+}

## Files

(none)
