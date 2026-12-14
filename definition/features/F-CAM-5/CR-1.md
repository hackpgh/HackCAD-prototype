---
id: F-CAM-5.CR-1
target: F-CAM-5
kind: revision
version: 0.3.0
date: 2026-12-14
summary: The Genmitsu is out of scope until its controller exists (SRC-32)
from: 33c735783204
to: c869e34e8705
---

## Clauses

@ meta.source
- [SRC-15#p34, SRC-15#p54, SRC-15#p56, SRC-15#p26, SRC-16#p25, SRC-16#p26, SRC-20#p24, SRC-20#p25, SRC-21#p14, SRC-29#p9, SRC-31]
+ [SRC-15#p34, SRC-15#p54, SRC-15#p56, SRC-15#p26, SRC-16#p25, SRC-16#p26, SRC-20#p24, SRC-20#p25, SRC-21#p14, SRC-29#p9, SRC-31, SRC-32]
@ N1 replace
- The Genmitsu runs the space's own controller software, with a bitsetter that measures the bit again after each change (SRC-31). The command it expects, and whether the G-code or the controller starts the measurement, are not yet known. Its profile cannot post until they are.
+ The Genmitsu is out of scope until the space has written its controller (SRC-32). Nothing here depends on it: it can be added later as a machine profile, without a change to HackCAD.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -24,2 +24,2 @@
 
-**Note.** The Genmitsu runs the space's own controller software, with a bitsetter that measures the bit again after each change (SRC-31). The command it expects, and whether the G-code or the controller starts the measurement, are not yet known. Its profile cannot post until they are.
+**Note.** The Genmitsu is out of scope until the space has written its controller (SRC-32). Nothing here depends on it: it can be added later as a machine profile, without a change to HackCAD.
```
