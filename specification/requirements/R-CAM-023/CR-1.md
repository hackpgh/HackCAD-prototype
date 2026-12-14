---
id: R-CAM-023.CR-1
target: R-CAM-023
kind: revision
version: 0.3.0
date: 2026-12-14
summary: The Genmitsu is out of scope until its controller exists (SRC-32)
from: a5d88ec8218e
to: a9420f0b4fb2
---

## Clauses

(none)

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -8,3 +8,3 @@
 
-**Given** a clean job on "Genmitsu (HackPGH)" as shipped, and then with its travel, feeds and spindle range filled in.
+**Given** a clean job on a machine without travel, feeds, spindle range and bit-change commands, and then with its travel, feeds and spindle range filled in.
 
```
