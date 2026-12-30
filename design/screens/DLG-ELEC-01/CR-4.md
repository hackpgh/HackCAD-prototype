---
id: DLG-ELEC-01.CR-4
target: DLG-ELEC-01
kind: correction
version: 0.17.4
date: 2026-12-30
issue: "#402"
summary: "design audit (#402): as built - suggested joints are fixed, display and see-through behaviour, fit and feed defaults, text messages, sketch pattern path, unbuilt parts of the assembly and board screens marked with their issues"
pins: [definition@0.12.4]
from: 4344b05bebfa
to: 875131210f60
---

## Clauses

@ E3 edit
~ File picker | `.kicad_pcb`, `.step`, `.stp` | shown for "Link a KiCad file"; picking a file links it at [-once-]{+once. Not built yet (#117)+}
@ E6 edit
~ Reference board routes | "Type measurements", "Board from photo" | opens DLG-ELEC-07 on the matching [-page-]{+page. Not built yet; a photo is #124 (#121)+}
@ S3 edit
~ state file not supported: the file is from another KiCad version → "This file was saved by KiCad 7. HackCAD reads KiCad 9 and 10. In KiCad, choose File ▸ Export ▸ STEP and link that file." with Choose another file (the numbers come from the file and the [-app)-]{+app). Not built yet (#117)+}
@ S4 edit
~ state file not readable: the file is damaged or is not a board → "HackCAD couldn't read a board in this file." with the first problem found and Choose another [-file-]{+file. Not built yet (#117)+}
@ I4 edit
~ exit: a reference board opens [-DLG-ELEC-07-]{+DLG-ELEC-07. Not built yet (#121)+}

## Files

(none)
