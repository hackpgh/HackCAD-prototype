---
id: SCR-SHELL-06.CR-5
target: SCR-SHELL-06
kind: correction
version: 0.6.2
date: 2026-12-15
issue: "#154"
summary: "as built (#154): a drag that begins on a ball of the axis widget rotates too, after 4 px; along the ring only the horizon tilts"
pins: [definition@0.4.0]
from: 2721393763f2
to: 26a7c402a731
---

## Clauses

@ I10 edit
~ dragging [-the ring of E7, or anywhere inside it but a ball,-]{+E7+} turns the model freely like a ball in the hand, about the point in the middle of the view: any direction, the horizon may tilt and the model may turn over [-(S5)-]{+(S5); along the ring only the horizon tilts; a drag that begins on a ball turns the model too, once the pointer has moved 4 px, so a shaking hand still clicks (I11)+}

## Files

(none)
