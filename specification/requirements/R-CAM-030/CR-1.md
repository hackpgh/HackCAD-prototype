---
id: R-CAM-030.CR-1
target: R-CAM-030
kind: revision
version: 0.3.0
date: 2026-12-14
summary: The Genmitsu is out of scope until its controller exists (SRC-32)
from: 569692b6e89e
to: 71e79033f995
---

## Clauses

(none)

## Files

```diff
--- a/TC-M1.md
+++ b/TC-M1.md
@@ -2,3 +2,3 @@
 id: TC-M1
-title: The Genmitsu in air
+title: A machine in air
 verifies: [C1, C4]
@@ -8,3 +8,3 @@
 
-**Given** the Genmitsu with its measured travel, no bit fitted, and a second person at the emergency stop.
+**Given** the Shapeoko, set up in the wizard as a new machine with measured travel, no bit fitted, and a second person at the emergency stop.
 
--- a/prose.md
+++ b/prose.md
@@ -10,4 +10,4 @@
 
-**Rationale.** The test and its corrections come from UC-19 (SRC-15#p56, SRC-16#p27). Scaling away a large error would hide a mistake in the units, which is a factor of 25.4. The 5%, the 0.5 mm and the feed limit are assumed. The test may run before the bit-change commands are known, so that the Genmitsu's travel and directions can be proved early; it still cannot be posted to.
+**Rationale.** The test and its corrections come from UC-19 (SRC-15#p56, SRC-16#p27). Scaling away a large error would hide a mistake in the units, which is a factor of 25.4. The 5%, the 0.5 mm and the feed limit are assumed. The test may run before the bit-change commands are known, so that the travel and directions of a new machine can be proved early; it still cannot be posted to.
 
-**Verification.** GoogleTest checks the text with the separate interpreter and applies corrections. The manual test runs on the Genmitsu. A machine with X reversed passes on the second test, and its circle still runs in the right direction.
+**Verification.** GoogleTest checks the text with the separate interpreter and applies corrections. The manual test runs on the Shapeoko, set up as if it were unknown. A machine with X reversed passes on the second test, and its circle still runs in the right direction.
```
