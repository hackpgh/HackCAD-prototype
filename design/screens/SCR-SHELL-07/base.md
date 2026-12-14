---
id: SCR-SHELL-07
title: Section view panel
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
serves: [F-VIEW-3]
satisfies: [F-VIEW-3.AC1, F-VIEW-3.AC2, F-VIEW-3.AC3]
over: SCR-SHELL-02
source: [SRC-15#p18, SRC-18#p28]
hash: 3d05cbdd4231
pins: [definition@0.2.0]
---

E1: "Plane" choices "Front", "Top", "Right", "Pick a face" | origin planes or a flat face | starts on the plane most square to the view
E2: Section plane in the viewport with an arrow | the offset | translucent; dragging the arrow moves it
E3: "Offset" field | the plane's distance from its start | follows the drag; accepts typed values and units
E4: "Flip" button | — | shows the other half
E5: "Done" and "Close section" buttons | — | Done keeps the slice and closes the panel; Close section restores the whole view
E6: "Section on" chip at the top of the viewport | the view state | shown while a slice is active and the panel is closed; a click reopens the panel
S1: state cutting: → cut faces are filled in the body's colour with diagonal hatching; everything in front of the plane is hidden
S2: state plane misses the model: → the panel says "The plane doesn't touch the model" and the model stays whole
S3: state curved face picked: → "Pick a flat face"; the plane does not change
I1: entry: View ▸ Section, or "Section" in command search
I2: dragging E2 updates the slice continuously
I3: Esc closes the panel and removes the slice
A1: the offset field can be changed with the arrow keys by 1 mm or 1/16 in, and the slice follows
<!-- file: prose.md -->
A slice through the view for checking walls, lips and clearances. It is a way of looking, not a feature: nothing joins the history and exports are unaffected. The hatching means colour is not the only cue for cut material. Arrow-key steps are assumed.
