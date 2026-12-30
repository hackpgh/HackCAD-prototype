---
id: M-MOT-1.CR-1
target: M-MOT-1
kind: correction
version: pending
date: 2026-12-30
issue: 108
summary: "as built (#108): links and drives with sizes, direction, offsets and motor steps as the project keeps them"
from: 5bbd038aa4aa
to: c0549d76ad11
---

## Clauses

@ F1 edit
~ id: string · key — for example [-link-2-]{+link-2, drive-1+} or study-1
@ F2 edit
~ kind: enum — link, drive or [-study-]{+study, kept in a list of its own for each+}
@ F3 edit
~ linkType: enum · optional — [-gear,-]{+gears,+} belt, [-leadscrew, rack-]{+screw+} or [-linkage-]{+rack+}
@ F4 replace
- ratio: string · optional — driven movement per unit of driver movement, as an expression
+ sizes: map · optional — teeth, driven teeth, pitch, lead and module as numbers, from which the ratio is worked out; each is read from the parts until it is typed
@ F5 replace
- drive: map · optional — motor, speed and steps per turn
+ speed: number · optional — of a drive, in rpm or mm/s; read from the motor part until it is typed
@ F9 insert after F8
+ reverse: boolean · optional — of a link: the other direction than the parts themselves would turn
@ F10 insert after F9
+ offsets: list<number> · optional — of a link: how far apart the two movements were when the link took hold, one for each driver
@ F11 insert after F10
+ motor: map · optional — of a link, for the firmware numbers: steps per turn, 200 by default, and microsteps, 16 by default
@ R1 edit
~ driver: → M-ASM-2 [-(1)-]{+(1..*)+} — the [-joint-]{+joints+} that [-leads-]{+lead; more than one only for lead screws that go together+}
@ R2 edit
~ driven: → M-ASM-2 [-(0..*)-]{+(0..1)+} — the [-joints-]{+joint+} that [-follow-]{+follows; none for a drive+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-Motion added on top of joints. A link makes one joint follow another by a ratio, as gears and belts do; a drive turns a joint; a study says which joint to run, over what range and what to plot (SRC-15#p17, SRC-15#p22). Plots and collisions are results and are not saved.
+Motion added on top of joints. A link makes one joint follow another by a ratio, as gears and belts do, and works in both directions; a drive turns a joint; a study says which joint to run, over what range and what to plot (SRC-15#p17, SRC-15#p22). Plots and collisions are results and are not saved. Links and drives are built (#108); studies (F6 to F8) are not yet.
```
