---
id: FL-SKETCH-01
title: Which plane a new sketch gets
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-1]
realizes: UC-SKETCH-01
source: [SRC-15#p10 UC-01, SRC-15#p23, SRC-16#p12]
maturity: draft
hash: cd12fc91de34
pins: [definition@0.10.1, design@0.15.4]
---

N1: start "Sketch with a face or plane selected" [SCR-SKETCH-01] → N2
N2: decision "Is the selection flat?" → N3 "yes" | N6 "no"
N3: decision "Is it large enough and facing the member?" → N4 "yes" | N5 "no"
N4: action "Attach to the face, origin at its centroid" → N9
N5: action "Offer Sketch on a plane through this" [DLG-SKETCH-01] → N7
N6: action "Offer a tangent plane or a projected sketch" [DLG-SKETCH-01] → N7
N7: decision "What does the member choose?" → N8 "a plane" | N4 "use the face anyway" | N10 "cancel"
N8: action "Attach to the chosen plane" → N9
N9: end "Sketch mode is open"
N10: end "No sketch is made"
