---
id: A-XCH-1.CR-2
target: A-XCH-1
kind: correction
version: 0.20.6
date: 2026-12-21
issue: "#53"
summary: "as built (#53): STEP in and out with AP242 or AP214, one Import step per occurrence, meshes and STEP parts as references with a lock, a move dialog and hiding, files read in a process of their own, and the viewer modules that the kernel's STEP module loads"
from: 81c9af79cc11
to: bc955c8da8fb
---

## Clauses

@ P5 edit
~ provides: import —{+ STEP as parts or references, and STL, OBJ and 3MF+} meshes as reference [-bodies;-]{+bodies, as the arguments of one command with the geometry in it;+} SVG and DXF as curves with their layers
@ K6 insert after K5
+ A file to import is untrusted: a shell MUST read it in a process of its own, so that a file that breaks the kernel's reader ends that process and not the app

## Files

(none)
