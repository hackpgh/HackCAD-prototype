---
id: R-VIEW-014.CR-1
target: R-VIEW-014
kind: correction
version: 0.8.8
date: 2026-12-15
issue: "#154"
summary: "as built (#154): a drag that begins on a ball of the axis widget rotates too, after 4 px; along the ring only the horizon tilts"
from: 5bc4be0c578a
to: 413b2249bff4
---

## Clauses

@ C5 edit
~ A-UI-1 MUST turn the camera freely while the [-ring, or the inside of the -]widget[- away from a ball,-] is dragged, as a trackball about the point at the centre of the [-view,-]{+view:+} a drag {+inside it +}across the [-widget's-]{+ring's+} full width [-turning-]{+turns+} the model by [-180°.-]{+180°, and a drag along the ring tilts the horizon by the angle gone round. A press on a ball becomes such a drag when the pointer has moved 4 px, and is a click (C6) until then.+}

## Files

(none)
