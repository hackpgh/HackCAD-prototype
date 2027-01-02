---
id: R-MOT-009.CR-1
target: R-MOT-009
kind: correction
version: pending
date: 2027-01-01
issue: "#111"
summary: "As built (#111): a study is stored as what was asked and never with its result, the earlier curve is that of the last run that differs, parts that a joint or a gear, rack or screw link connects are not compared, overlaps from before the movement are listed and not followed, and a switch without a stated travel or without a cap over it is not checked"
from: 769b7ef82086
to: 9d9afa41bdbc
---

## Clauses

@ C5 edit
~ A-MOT-1 MUST leave out pairs that a joint {+connects, that gears, a rack +}or{+ a lead screw let work on each other, or that+} an intended fit holds in [-contact.-]{+contact, and say that parts connected by a joint are not compared.+}
@ C9 insert after C8
+ A-MOT-1 MUST list a pair that shares volume before anything moves, and say that it is not followed.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -4,3 +4,4 @@
 - The motion engine must stop playback at the first contact and report both parts, the time and the joint values.
-- The motion engine must include reference bodies unless the member turns them off, and must leave out pairs that a joint or an intended fit holds in contact.
+- The motion engine must include reference bodies unless the member turns them off, and must leave out pairs that a joint connects, that gears, a rack or a lead screw let work on each other, or that an intended fit holds in contact, and must say that parts connected by a joint are not compared.
+- The motion engine must list a pair that shares volume before anything moves, and say that it is not followed.
 - The motion engine must report each pair of parts that are not joined and come closer than 20 mm at the end of a joint's travel, or closer than 1 mm at any time, with the distance and the moment.
```
