---
id: R-CAM-029.CR-1
target: R-CAM-029
kind: revision
version: 0.3.0
date: 2026-12-14
summary: The Genmitsu is out of scope until its controller exists (SRC-32)
from: 24a31a678c4f
to: ca9ef4d1110d
---

## Clauses

@ V1 edit
~ [-The-]{+An+} [-Genmitsu's-]{+incomplete+} profile becomes Ready only after its travel, feeds, spindle and bit-change commands are supplied and the air-cut test is confirmed.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -2,3 +2,3 @@
 id: TC-1
-title: Finish the Genmitsu
+title: Finish an incomplete machine
 verifies: [C1, C2, C3, C4, C7, C8]
@@ -8,3 +8,3 @@
 
-**Given** the shipped Genmitsu profile.
+**Given** a saved profile "Desk mill (test)" whose first missing value is travel X.
 
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** A wizard asks for what HackCAD must know about a machine and explains how to measure it. Nothing is filled in with a guess. The Genmitsu starts here, at its missing travel.
+**Requirement.** A wizard asks for what HackCAD must know about a machine and explains how to measure it. Nothing is filled in with a guess. An incomplete machine opens at its first missing value.
 
@@ -11,2 +11,2 @@
 
-**Verification.** Qt Test walks through the wizard; GoogleTest covers limits and saving. The Genmitsu's profile becomes Ready only after its travel, feeds, spindle and bit-change commands are supplied and the air-cut test is confirmed.
+**Verification.** Qt Test walks through the wizard; GoogleTest covers limits and saving. An incomplete profile becomes Ready only after its travel, feeds, spindle and bit-change commands are supplied and the air-cut test is confirmed.
```
