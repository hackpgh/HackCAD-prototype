---
id: SCR-SHELL-07
title: Section view panel
status: active
version: 0.17.1
rev: 4
maturity: draft
area: SHELL
serves: [F-VIEW-3]
satisfies: [F-VIEW-3.AC1, F-VIEW-3.AC2, F-VIEW-3.AC3, F-VIEW-3.AC4]
over: SCR-SHELL-02
source: [SRC-15#p18, SRC-18#p28]
hash: 155c86f7b2fc
pins: [definition@0.12.1]
---

E1: "Plane" choices "Front", "Top", "Right", "Pick a face" | origin planes or a flat face | starts on the plane most square to the view, through the middle of the model; after "Pick a face" the panel asks "Click a flat face of the model", and the plane stays where that face was, also when the model changes
E2: Section plane in the viewport with an arrow | the offset | a translucent rectangle with a dashed outline, a little larger than the model; dragging the arrow moves it, and its label shows the offset; hidden while the panel is closed
E3: "Offset" field | the plane's distance from its start | follows the drag; accepts typed values and units; a positive offset goes away from the eye, and into the body from a picked face
E4: "Flip" button | — | shows the other half
E5: "Done" and "Close section" buttons | — | "Done" keeps the slice and closes the panel; "Close section" restores the whole view
E6: "Section on" chip at the top of the viewport | the view state | shown while a slice is active and the panel is closed; a click reopens the panel, where "Close section" is
S1: state cutting: → cut faces are filled in the body's colour with diagonal hatching; everything in front of the plane is hidden, and cannot be pointed at or clicked
S2: state plane misses the model: → the panel says "The plane doesn't touch the model" and the model stays whole; not while the plane lies in the picked face
S3: state curved face picked: → the panel says "Pick a flat face"; the plane does not change
I1: entry: View ▸ Section, or "Section" in command search; not available without a body, with the reason "There is no body to cut yet"
I2: dragging E2 updates the slice continuously
I3: Esc closes the panel and removes the slice, as "Close section" does; opening a project does too
I4: starting a tool or changing to another workspace closes the panel and keeps the slice, as "Done" does
A1: the offset field can be changed with the arrow keys by 1 mm or 1/16 in, and the slice follows
