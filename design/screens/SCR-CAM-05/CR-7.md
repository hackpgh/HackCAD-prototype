---
id: SCR-CAM-05.CR-7
target: SCR-CAM-05
kind: correction
version: pending
date: 2027-01-01
issue: 125
summary: "As built (#125): the source lists what the last update changed by itself"
pins: [definition@0.12.4]
from: 77cd942b7ea2
to: 42c0cfb6a505
---

## Clauses

@ E1 edit
~ Source | board | For a board of the project "From the board ‹name› · linked" with Go to the board, and Update job when the board changed; a board from files is a part of the project, whose files Import copper layers (DLG-CAM-07) read, and has no such line. {+After an update it lists what the update changed by itself, such as new places of the pins or a depth that goes through a thicker board, until the next update. +}It stands above the sequence and above the values of an isolation

## Files

(none)
