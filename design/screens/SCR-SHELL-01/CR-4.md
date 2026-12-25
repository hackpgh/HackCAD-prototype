---
id: SCR-SHELL-01.CR-4
target: SCR-SHELL-01
kind: correction
version: pending
date: 2026-12-23
issue: "#60"
summary: "as built (#60): the Samples part (E9) is the sample gallery of SCR-LIB-03, offline shows HackCAD's own samples (S7), and File > Open recent lists the projects of E6 (I4)"
pins: [definition@0.11.2]
from: 5c0f6fa8572b
to: b02a5464244a
---

## Clauses

@ E9 edit
~ "Samples" gallery | the {+samples of HackCAD, of the +}space library{+ and the member's own+} | a card per published sample project; its content belongs to the library design{+ (SCR-LIB-03)+}
@ S7 edit
~ state samples unavailable: the space library cannot be reached → "Samples" shows [-"The-]{+HackCAD's+} [-space-]{+own+} [-library-]{+samples+} [-isn't-]{+and+} [-connected";-]{+"Space samples are offline";+} the rest of the screen works
@ I4 edit
~ drop a `.hackcad` file on the window → opens it, as E7 [-does-]{+does; File ▸ Open recent lists the same projects as E6+}

## Files

(none)
