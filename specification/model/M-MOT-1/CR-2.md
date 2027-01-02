---
id: M-MOT-1.CR-2
target: M-MOT-1
kind: correction
version: pending
date: 2027-01-01
issue: "#111"
summary: "As built (#111): a study is stored as what was asked and never with its result, the earlier curve is that of the last run that differs, parts that a joint or a gear, rack or screw link connects are not compared, overlaps from before the movement are listed and not followed, and a switch without a stated travel or without a cap over it is not checked"
from: c0549d76ad11
to: 156fa8af6c9b
---

## Clauses

@ F6 replace
- study.range: string · optional — one cycle, full travel of each joint, or from and to values
+ study.kind: enum · of a study — turn for one turn of a motor, travel for every joint to its limits, press for every switch with a button, or custom for values over time
@ F7 replace
- study.plots: list<string> · optional — joint values to record
+ study.plots: list<map> · optional — the joints with their free movement that are shown as curves, at most 6; none for the one that HackCAD picks
@ F8 edit
~ [-study.envelopes:-]{+study.references:+} [-list<string>-]{+boolean+} · [-optional-]{+of a study+} — {+whether +}reference [-instances,-]{+bodies,+} such as a camera, [-that -]count as [-obstacles-]{+obstacles; true unless turned off+}
@ F12 insert after F11
+ study.collisions: boolean · of a study — whether it looks for parts that hit each other; true unless turned off
@ F13 insert after F12
+ study.mate: string · optional — of one turn: the joint whose motor turns
@ F14 insert after F13
+ study.rows: list<map> · optional — of a custom study: for each joint its values in mm or degrees at times in seconds; between two of them it moves evenly
@ R1 edit
~ driver: → M-ASM-2 (1..*) —{+ of a link or a drive:+} the joints that lead; more than one only for lead screws that go together

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-Motion added on top of joints. A link makes one joint follow another by a ratio, as gears and belts do, and works in both directions; a drive turns a joint; a study says which joint to run, over what range and what to plot (SRC-15#p17, SRC-15#p22). Plots and collisions are results and are not saved. Links and drives are built (#108); studies (F6 to F8) are not yet.
+Motion added on top of joints. A link makes one joint follow another by a ratio, as gears and belts do, and works in both directions; a drive turns a joint; a study says which joint to run, over what range and what to plot (SRC-15#p17, SRC-15#p22). Plots and collisions are results and are not saved. Links and drives are built (#108), and studies (#111).
```
