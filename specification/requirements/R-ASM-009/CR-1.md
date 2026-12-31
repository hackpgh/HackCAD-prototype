---
id: R-ASM-009.CR-1
target: R-ASM-009
kind: revision
version: pending
date: 2026-12-30
issue: 104
summary: "as built (#104): threads, inserts, pressed library parts and pocket-hole screws are listed as intended with the reason, and a check can be stopped"
from: f4fb5b1f274c
to: db7e8bccb7f1
---

## Clauses

@ C3 edit
~ A-ASM-1 MUST list an overlap that [-comes-]{+is+} [-from-]{+meant apart, with what it is:+} a fit stored on a [-feature apart as intended,-]{+feature,+} as long as [-it-]{+the overlap+} is no deeper than that [-fit.-]{+fit, a screw in the thread of its hole, an insert or a pressed library part in its hole, and the screw of a pocket-hole joint.+}
@ C9 edit
~ A-ASM-1 MUST{+ let the member stop a check and go on working while it runs, and+} check the handheld's nine bodies in under 2 s, and 500 parts in under 30 s in the background, on the minimum hardware.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -3,3 +3,3 @@
 - The assembly solver must report each pair of bodies whose shared volume is more than 0.001 mm3, with both names and the volume, and must not report parts that only touch.
-- The assembly solver must list an overlap that comes from a fit stored on a feature apart as intended, as long as it is no deeper than that fit.
+- The assembly solver must list an overlap that is meant apart, with what it is: a fit stored on a feature, as long as the overlap is no deeper than that fit, a screw in the thread of its hole, an insert or a pressed library part in its hole, and the screw of a pocket-hole joint.
 - The assembly solver must report the smallest distance between bodies that do not touch, with both names.
@@ -8,5 +8,5 @@
 - The assembly solver must mark the result out of date when a part, a joint value or a fit changes, and must report a body that could not be checked instead of leaving it out.
-- The assembly solver must check the handheld's nine bodies in under 2 s, and 500 parts in under 30 s in the background, on the minimum hardware.
+- The assembly solver must let the member stop a check and go on working while it runs, and must check the handheld's nine bodies in under 2 s, and 500 parts in under 30 s in the background, on the minimum hardware.
 
-**Rationale.** Fits by design are listed apart (SRC-18#p28). Open drawers and the mill's envelope are checked in SRC-23#p16. A silent omission would look like a pass. The volume limit and the times are assumed.
+**Rationale.** Fits by design are listed apart (SRC-18#p28); a screw is drawn at its full diameter and a thread is not cut into the hole, so without its own line every screw would look like a mistake. Open drawers and the mill's envelope are checked in SRC-23#p16. A silent omission would look like a pass. The volume limit and the times are assumed.
 
```
