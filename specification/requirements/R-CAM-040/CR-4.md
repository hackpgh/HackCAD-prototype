---
id: R-CAM-040.CR-4
target: R-CAM-040
kind: clarification
version: pending
date: 2026-12-30
issue: "#425"
summary: "as built (#425): the message as it is shown, and what the test of a changed setup checks"
from: 5d8fad826bd2
to: bd74bb111801
---

## Clauses

(none)

## Files

```diff
--- a/TC-9.md
+++ b/TC-9.md
@@ -12,2 +12,2 @@
 
-**Then** the key of the job changes, the paths of the later setup are made again for the new blank, and the message names what has to be cut now; a change that leaves the blank as it is changes no path of the other setup.
+**Then** the key of the job changes, the paths of the later setup are made again for the new blank, and the message names what has to be cut now.
--- a/prose.md
+++ b/prose.md
@@ -6,3 +6,3 @@
 - A depth that does not reach the part, goes deeper than the hole, or differs from what a screw head or the width of a line asks for must be refused with the reason.
-- A setup must start from the blank as the setups before it leave it. When facing in Setup A takes 3 mm off a blank of 18 mm, Setup B counts on 15 mm.
+- A setup must start from the blank as the setups before it leave it. When facing in setup A takes 3 mm off a blank of 18 mm, setup B counts on 15 mm.
 - The program cannot know what was really cut. It must say what it assumes: what has to be cut first and how thick the blank is then.
```
