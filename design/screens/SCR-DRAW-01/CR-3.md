---
id: SCR-DRAW-01.CR-3
target: SCR-DRAW-01
kind: revision
version: pending
date: 2026-12-25
issue: "#68"
summary: "as built (#68): what the hint bar says of a dimension that lost its edge or its size, the state to check with Keep it, what Import model dims says of sizes without a place, Esc and the last view"
pins: [definition@0.11.2]
from: fdf54e9b3498
to: eff18dcd62b7
---

## Clauses

@ S3 edit
~ state for review: a dimension or frame lost its edge → amber with an exclamation [-circle-]{+circle;+} [-and-]{+chosen, the hint bar says+} "The edge this measured is [-gone-]{+gone",+} [-·-]{+or+} [-Pick-]{+"The size this showed is gone" for one that came from the model, with the choices "Pick+} another [-edge-]{+edge"+} [-or-]{+and+} [-Remove"-]{+"Remove"+}
@ S7 insert after S6
+ state to check: only an edge like the one that was measured was found → amber with its last value, as S3; chosen, the hint bar asks "The edge this measured has changed · Is this still the one?" with the choices "Pick another edge", "Remove" and "Keep it"
@ I6 replace
- Import model dims → places them; Undo takes them all away again
+ Import model dims → places them; Undo takes them all away again; the hint bar says how many were placed and how many have no place, and the properties list those with the reason
@ I8 edit
~ D starts [-Dimension;-]{+Dimension, and Esc takes back the last pick, then ends it;+} Delete removes the selected dimension or [-view;-]{+view, but not the last view of a sheet;+} Ctrl/Cmd+E exports

## Files

(none)
