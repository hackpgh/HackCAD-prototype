---
id: M-ASM-2.CR-1
target: M-ASM-2
kind: correction
version: pending
date: 2026-12-28
issue: "#103"
summary: "as built (#103): own solver in space, a set of joints of which none can be left out, one still part per sub-assembly, suggestions for library parts only and as fixed joints, limits of the automatic joints, ends and values as the project keeps them"
from: f57a464b0a19
to: 507ff76346e0
---

## Clauses

@ F1 edit
~ id: string · key — for example [-joint-4-]{+mate-4; the joints of woodwork have the IDs joint-n+}
@ F3 replace
- frameA: ConnectorRef — connector, face or edge on the first instance
+ still: End — the part that stays: the way to it through the sub-assemblies, what was picked on it (the whole part, a face, an edge or a corner, by its lasting name), whether that is a line, a flat face or a point, and its frame in the axes of the source part
@ F4 edit
~ [-frameB:-]{+moving:+} [-ConnectorRef-]{+End+} — the [-matching-]{+same+} [-place on-]{+for+} the [-second-]{+part+} [-instance-]{+that moves+}
@ F5 replace
- offset: Transform · optional — gap, flip or turn between the frames
+ offset: Transform — where the frame of the moving end is in that of the other with all values at 0: as the parts stood when they were joined, or brought together, or turned round
@ F6 edit
~ limits: map · optional — lowest and highest value per free [-movement,-]{+movement+} [-as-]{+(travel,+} [-expressions-]{+turn, x, y, tilt_x, tilt_y), each a number or a formula with its last value+}
@ F7 edit
~ [-value:-]{+values:+} map — current position of each free [-movement-]{+movement, in mm or degrees+}
@ F8 insert after F7
+ automatic: bool — made by HackCAD because two parts touch
@ R1 edit
~ [-instanceA:-]{+still:+} → M-ASM-1 (1) — the part that stays
@ R2 edit
~ [-instanceB:-]{+moving:+} → M-ASM-1 (1) — the part that moves
@ R3 edit
~ interfaceSketch: → M-SKT-1 (0..1) — a shared shape one part adds and the other cuts, with a clearance per [-side-]{+side; not built yet+}
@ R4 insert after R3
+ parent: → M-ASM-1 (0..1) — the sub-assembly it belongs to; none for the assembly of the project

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
-Says how two instances are connected and how they can still move. It joins a named frame on one instance to a named frame on the other (SRC-15#p17). Limits accept parameters, so a slider can run from 0 to `travel`.
+Says how two instances are connected and how they can still move. It joins a named frame on one instance to a named frame on the other (SRC-15#p17). The frames are kept in the joint, so a joint holds its parts before their shapes are worked out and when a source is missing; they are read again from the faces and edges after a change of the shape.
+
+The code says `mate`, because a joint in the code is one that cuts wood; members read "Joint" for both. Limits accept parameters, so a slider can run from 0 to `travel`.
```
