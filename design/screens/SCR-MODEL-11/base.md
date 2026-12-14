---
id: SCR-MODEL-11
title: Pattern, Mirror and Combine
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
serves: [F-FEAT-6]
satisfies: [F-FEAT-6.AC1, F-FEAT-6.AC2, F-FEAT-6.AC3, F-FEAT-6.AC4, F-FEAT-6.AC6]
source: [SRC-15#p26, SRC-18#p25, SRC-25#p6, SRC-25#p11, SRC-27#p9]
hash: f83a03a6342a
pins: [definition@0.2.0]
---

E1: Items | picked steps or bodies | "Cell (body)".
E2: Kind | Linear, Circular, Along path | changes the fields below.
E3: Linear | Direction 1 and 2, each with Count and Spacing | the second direction is off by default.
E4: Circular | Axis, Count, Angle (360° by default) | equal spacing over the angle.
E5: Along path | Path, Count, Keep upright or follow the path | —
E6: Spacing | a value, or Fit evenly | Fit evenly needs a length: the body's inside or a picked edge.
E7: Merge into one body | tick box | for bodies.
E8: Mirror plane | plane, flat face, or a part's Mid-plane | Mirror only.
E9: Keep linked | switch, on by default | Mirror only.
E10: Combine | Body, Other bodies, Join / Cut / Intersect, Keep the other bodies | Combine only.
E11: Make this an idler end | menu item on a mirrored copy | asks for the slot length, default 10 mm.
E12: Mirror tooltip | on the tool | "Makes a matching copy on the other side".
S1: count 0: no copies and no original; the step stays in the history, marked "0 copies".
S2: count 1: only the original.
S3: copies that miss the body: those copies are amber, "2 copies do not touch the part".
S4: bodies that do not touch when merged: "These bodies do not touch, so they stay separate".
S5: no motor holes on the copy: E11 is grey with "Works on a copy of a motor mount".
I1: entry: P for Pattern; Mirror and Combine on the toolbar.
I2: in the viewport each copy has a dot; a click on the dot skips that copy.
A1: counts and spacings are announced with the resulting total ("3 by 2, 6 copies").
<!-- file: prose.md -->
Copies are always equal to the original. Mirror says what it does in its tooltip, because members expected more from it than a mirror image.
