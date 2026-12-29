---
id: M-CAM-3.CR-1
target: M-CAM-3
kind: correction
version: pending
date: 2026-12-28
issue: "#91"
summary: "as built (#91): the tool library, the choice of a bit and its numbers without toolpaths. The starter set holds bits whose makers publish sizes and speeds, says where each number comes from and never counts as owned; a bit is added, changed and removed in the library of the space or of the member. Typed needs stand in for the shapes until #92; one material per job; Gentle, Normal and Fast from the published chip load within the limits of the machine, never deeper than published; no number where none is published; nobody has cut with them. A missing bit is named with what each other bit changes; tool numbers can be renumbered. Screens SCR-CAM-01, 02, 06 and the settings page as they are"
from: b5038a601501
to: b8eca56402a0
---

## Clauses

@ F1 edit
~ id: string · key — for example [-flat-1-4-2f-]{+carbide3d-201; it is also the name of its file+}
@ F2 edit
~ [-shopName:-]{+name:+} string — [-the label on-]{+what+} the [-drawer-]{+shop calls it+}
@ F3 edit
~ type: enum — flat, ball, [-bullnose,-]{+bull_nose,+} [-vbit,-]{+v_bit,+} [-taperedball,-]{+tapered_ball,+} drill, countersink, surfacing or [-compression-]{+tap+}
@ F4 edit
~ diameter: decimal — in [-mm,-]{+the+} [-also-]{+unit+} [-kept-]{+of the bit (inches or mm),+} as [-typed-]{+typed;+} [-in-]{+converted+} [-inches-]{+without rounding+}
@ F5 edit
~ geometry: map — cutting length, [-total-]{+reach+} [-length,-]{+below the holder, shank,+} flutes, [-tip-]{+and+} [-angle,-]{+the angle of the+} tip [-width-]{+or+} [-or-]{+the+} corner [-radius,-]{+radius+} [-as-]{+where+} the type [-needs-]{+has one+}
@ F6 edit
~ [-direction:-]{+flute:+} enum · optional — upcut, [-downcut-]{+downcut, compression+} or [-compression-]{+straight+}
@ F7 replace
- presets: list<Preset> — chip load, feed, plunge, speed and depth per material
+ cutting: map — per material: chip load, depth per pass and spindle speed, each only when a source gives it, and a note; feed and plunge are worked out
@ F8 replace
- owned: bool — the space has this bit
+ inDrawer: bool — false for a bit that is known and not there; a bit of the starter set is never owned
@ F9 replace
- number: int · optional — tool number used in G-code
+ number: int — the tool number for G-code; kept by the job (M-CAM-2.F16), not by the library
@ F10 insert after F9
+ drawer: string · optional — where it is
@ F11 insert after F10
+ source: map — of a starter bit: where its sizes and its speeds come from, with the link and the day they were read
@ I3 insert after I1
+ A cutting length MUST NOT be greater than the reach, nor an angle outside 10 to 170 degrees

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-A cutter in the tool library. It has the name members use for it, its shape, and tested feeds per material, so the app can recommend it and simulate it (SRC-15#p55-56). Bits the space owns are preferred.
+A cutter in the tool library. It has the name members use for it, its shape, and chip loads, depths and speeds per material with the source that published them, so the app can recommend it and simulate it (SRC-15#p55-56). Bits the space owns are preferred. The starter set that comes with HackCAD does not say what a space has: a bit counts as owned only when somebody saved it in the library of the space or in their own. Nobody has cut with the numbers yet.
```
