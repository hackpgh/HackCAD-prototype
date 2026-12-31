---
id: M-ELEC-1.CR-2
target: M-ELEC-1
kind: correction
version: pending
date: 2026-12-30
issue: "#120"
summary: "As built: the wiring list and the pin map as views of the circuit, where the lengths and the abilities come from, lists of pins that fit in place of a click on the board, the limits of a pasted list, and what the circuit keeps of a loose wire and a name in code (#120)"
from: b8981e31d4b8
to: df462975b461
---

## Clauses

@ F6 replace
- offBoard: bool — wired to the board instead of mounted on it
+ body: string · optional — the bought part of the model that this part of the circuit is; set for a part that stands beside the boards
@ F7 replace
- wires: list<Wire> · optional — for off-board parts: from, to, length and gauge
+ wires: list<Wire> · optional — the loose wires a member drew or gave a length: from, to and the typed length; every other row of the wiring list is worked out
@ F11 insert after F10
+ names: map · optional — the names in code that a member gave to pins of a controller, by designator.number

## Files

(none)
