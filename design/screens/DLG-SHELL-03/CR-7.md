---
id: DLG-SHELL-03.CR-7
target: DLG-SHELL-03
kind: revision
version: pending
date: 2026-12-22
issue: "#138"
summary: "as built (#138): page Network explains what the update check sends (E6) and shows a newer version with 'Open the release page' (S5), opened in the system's browser only on a click"
pins: [definition@0.11.2]
from: b4cd2b1a7e43
to: d4db9779949d
---

## Clauses

@ E6 edit
~ Page "Network": "Check for updates" switch | the member's settings | off at first; {+under it "When HackCAD starts, it asks GitHub for the newest version. It sends only its own version and the kind of system"; +}a line says "HackCAD sends nothing unless you ask it to"
@ S5 insert after S4
+ state newer version found, on page "Network": → "HackCAD ‹version› is out" and a button "Open the release page", which opens the release page in the system's browser only when clicked

## Files

(none)
