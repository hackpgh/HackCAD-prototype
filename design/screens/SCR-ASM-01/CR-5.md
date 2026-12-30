---
id: SCR-ASM-01.CR-5
target: SCR-ASM-01
kind: correction
version: 0.17.4
date: 2026-12-30
issue: "#402"
summary: "design audit (#402): as built - suggested joints are fixed, display and see-through behaviour, fit and feed defaults, text messages, sketch pattern path, unbuilt parts of the assembly and board screens marked with their issues"
pins: [definition@0.12.4]
from: 6d044c4e9247
to: 82c664bee155
---

## Clauses

@ E5 edit
~ Joint suggestion | connectors | A part dropped from the library is shown in place with "Enter to accept · Tab for next (1 of 4)"; Esc leaves it where it was [-dropped-]{+dropped; what is offered is always a fixed joint+}
@ E6 edit
~ Process filter | chips | Row of chips above the tree; several can be on, and "Showing 12 of 31" appears beside [-them-]{+them. Not built yet (#104)+}
@ E8 edit
~ Placement count | part constraints | In the status block: "6 placed · 2 [-free"-]{+free". Not built yet (#105)+}
@ S1 edit
~ state empty: nothing is placed → "Nothing is placed yet · Choose Insert [-in-]{+to place a part, or insert one from+} the [-toolbar, or a part of the library."-]{+library"+}

## Files

(none)
