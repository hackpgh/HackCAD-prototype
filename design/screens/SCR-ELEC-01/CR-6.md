---
id: SCR-ELEC-01.CR-6
target: SCR-ELEC-01
kind: correction
version: pending
date: 2026-12-30
issue: "#127"
summary: "As built: a wire that adds a connection to the circuit says which one, with Undo beside the message (#127)"
pins: [definition@0.12.4]
from: 977b51b949cd
to: 2ee22cc373a4
---

## Clauses

@ S8 insert after S7
+ state new in the circuit: a wire, solder or a mended strip joined pins that the circuit did not connect → the message under the board reads, for example, "The circuit has a new connection: D2: U1 to U1." with the button "Undo"

## Files

(none)
