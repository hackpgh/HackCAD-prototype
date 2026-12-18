---
id: SCR-SHELL-01.CR-3
target: SCR-SHELL-01
kind: correction
version: 0.10.8
date: 2026-12-18
issue: "#219"
summary: "as built (#219): the lines of the tutorial card go on in a second line where the card has no room"
pins: [definition@0.5.0]
from: 28cc12b10f65
to: 5c0f6fa8572b
---

## Clauses

@ E10 edit
~ "10-minute tutorial" card | the selected type's tutorial | names the project it builds, such as "Phone stand"; starts [-SCR-HELP-04-]{+SCR-HELP-04; the card is as wide as its picture, and a line too long for it goes on in a second line+}

## Files

(none)
