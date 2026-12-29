---
id: R-ELEC-005.CR-1
target: R-ELEC-005
kind: correction
version: pending
date: 2026-12-28
issue: "#119"
summary: "as built (#119): joined holes are told apart by a band and larger holes, not by colour alone, within 16 ms on a full breadboard; words for free holes, strips and rails"
from: 1011e192f6bd
to: ecb001cd8be2
---

## Clauses

@ C3 edit
~ A-REND-1 MUST light up those holes while the pointer is on the hole and stop when it [-leaves.-]{+leaves, with a band around the group and larger outlined holes so that the group does not depend on colour, and do so within 16 ms on a full breadboard.+}
@ C4 edit
~ A-UI-1 MUST show a tooltip that names the group in words and lists its parts, in the form "Column 19, rows f–j: LDR1 leg, R2 leg", followed by the net name if there is [-one.-]{+one, or "free" when nothing is plugged in.+}

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -10 +10,3 @@
 When the hole cursor is moved to g19 with the arrow keys, then the accessible text is the same string.
+Given a full breadboard, when the pointer moves over its holes, then each move takes at most 16 ms.
+Given the picture without colour, then the lit holes still differ from the others.
--- a/prose.md
+++ b/prose.md
@@ -4,2 +4,4 @@
 
+On a stripboard and a perfboard the words are "Strip c, columns 1–24" and "Hole c4". The holes of a rail are counted along the rail, so "−16" is the sixteenth hole and not column 16. Cuts, bridges and wires that a project file holds are counted; the app cannot draw or make them yet (#127).
+
 **Rationale.** The proposals call this the most useful single aid for breadboard work (SRC-28#p10): members see how a breadboard is wired inside without having to learn it first.
```
