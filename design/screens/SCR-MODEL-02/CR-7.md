---
id: SCR-MODEL-02.CR-7
target: SCR-MODEL-02
kind: revision
version: 0.15.0
date: 2026-12-19
issue: "#271"
summary: "SRC-42 (#271, #272): a chosen step glides to the middle of the 3D view, never closer (SCR-SHELL-06 S8 I17, SCR-MODEL-02 I1); Bring into view, Shift+F (SCR-SHELL-06 E14 I18, I7); setting to turn it off (DLG-SHELL-03 E7); UC-MODEL-14"
pins: [definition@0.10.0]
from: 6f436c3afe82
to: d25cddfc24cd
---

## Clauses

@ meta.serves
- [F-HIST-1, F-HIST-2 (S3 S4 S5 I7), F-HIST-3 (E2 E6 E7 S7 I2), F-HIST-4 (S6 I4)]
+ [F-HIST-1, F-HIST-2 (S3 S4 S5 I7), F-HIST-3 (E2 E6 E7 S7 I2), F-HIST-4 (S6 I4), F-VIEW-1 (I1)]
@ meta.satisfies
- [F-HIST-1.AC1, F-HIST-1.AC2, F-HIST-1.AC3, F-HIST-1.AC4, F-HIST-1.AC5, F-HIST-3.AC1, F-HIST-3.AC2, F-HIST-3.AC3, F-HIST-3.AC5, F-HIST-2.AC4]
+ [F-HIST-1.AC1, F-HIST-1.AC2, F-HIST-1.AC3, F-HIST-1.AC4, F-HIST-1.AC5, F-HIST-3.AC1, F-HIST-3.AC2, F-HIST-3.AC3, F-HIST-3.AC5, F-HIST-2.AC4, F-VIEW-1.AC17]
@ meta.source
- [SRC-16#p5, SRC-16#p14, SRC-16#p28, SRC-18#p20, SRC-18#p21, SRC-28#p5, SRC-28#p6]
+ [SRC-42, SRC-16#p5, SRC-16#p14, SRC-16#p28, SRC-18#p20, SRC-18#p21, SRC-28#p5, SRC-28#p6]
@ I1 edit
~ click a step → the history rolls back to [-it;-]{+it, and the 3D view brings what the step drew or changed to its middle (SCR-SHELL-06.I17);+} click Roll to end → the finished [-part.-]{+part, brought into view the same way.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 As built, a step opened again by a double-click or Edit fills its tool's panel; the model changes when OK or Back to latest is clicked, not while the values are typed. The fillet's edges show without the letter badges they have while being picked.
+
+**The view follows the chosen step (SRC-42).** A click on a step rolls the history back and, once the shape shows, the 3D view glides to what the step drew or changed (SCR-SHELL-06.I17), so stepping through a part never leaves it at the edge of the view.
```
