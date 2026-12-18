---
id: SCR-MODEL-11
title: Pattern, Mirror and Combine
status: active
version: 0.12.4
rev: 2
area: MODEL
maturity: draft
serves: [F-FEAT-6]
satisfies: [F-FEAT-6.AC1, F-FEAT-6.AC2, F-FEAT-6.AC3, F-FEAT-6.AC4, F-FEAT-6.AC6]
source: [SRC-15#p26, SRC-18#p25, SRC-25#p6, SRC-25#p11, SRC-27#p9]
hash: 3f3ab86ee2e8
pins: [definition@0.7.0]
---

E1: Items | the picked body | "Cell (body)"; steps are picked through the API only.
E2: Kind | Linear, Circular, Along path | changes the fields below; Along path is grey, "Along path comes in a later version; the API can do it already".
E3: Linear | Direction 1 and 2, each with Count and Spacing | the second direction is off by default.
E4: Circular | Axis (X, Y or Z through the origin, Z by default), Count, Angle (360° by default) | equal spacing over the angle.
E5: Along path | Path, Count, Keep upright or follow the path | —
E6: Spacing | a value, or Fit evenly | with Fit evenly the field becomes Over: the length, from the origin, that the copies share.
E7: Merge into one body | tick box | for bodies.
E8: Mirror plane | Right, Front or Top plane with an offset, Mid-plane across X, Y or Z of the body, or A flat face | Mirror only.
E9: Keep linked | switch, on by default | Mirror only.
E10: Combine | Body, Other bodies, Join / Cut / Intersect, Keep the other bodies | Combine only.
E11: Make this an idler end… | item of the Insert menu in the Model workspace, on a mirrored copy | asks for the slot length in the panel, default 10 mm.
E12: Mirror help | on the tool | the card says "Copy to the other side"; the command search says "Makes a matching copy on the other side".
S1: count 0: no copies and no original; the panel says "0 copies: the original goes too"; the step stays in the history, marked "0 copies".
S2: count 1: only the original, "1 copy".
S3: copies that miss the body: the step is amber, "2 copies do not touch the part."
S4: bodies that do not touch when merged: "These bodies do not touch, so they stay separate."
S5: no motor holes on the copy: E11 is grey with "Works on a copy of a motor mount".
I1: entry: P for Pattern; Mirror and Combine on the toolbar.
I2: in the viewport each copy has a dot; a click on the dot skips that copy.
A1: counts and spacings are announced with the resulting total ("3 by 2, 6 copies").
