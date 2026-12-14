---
id: SCR-SHELL-01.CR-2
target: SCR-SHELL-01
kind: correction
version: 0.4.6
date: 2026-12-14
issue: "#8"
summary: Only the selected card has the coloured border, the focus is a dotted line; long folders lose their middle; one file is listed once (#8)
pins: [definition@0.3.0]
from: 69ead00012f3
to: 28cc12b10f65
---

## Clauses

@ E6 edit
~ "Recent" list | the member's last ten projects | newest first; thumbnail, name, folder and last-opened date; a {+folder too long for its row loses its middle ("…"), and hovering the row shows the whole path; one file is listed once, however its path is written; a +}click opens the project
@ A3 insert after A2
+ only the selected card has the coloured border; the card with the keyboard focus, selected or not, has a dotted line inside its border

## Files

(none)
