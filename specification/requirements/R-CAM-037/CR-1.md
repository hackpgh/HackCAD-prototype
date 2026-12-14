---
id: R-CAM-037.CR-1
target: R-CAM-037
kind: revision
version: 0.3.0
date: 2026-12-14
summary: The Genmitsu is out of scope until its controller exists (SRC-32)
from: 0431e40e2dcb
to: 13a228d49e29
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -10,3 +10,3 @@
 
-**Rationale.** UF-63 asks for the fallback without a probe, and SRC-19#p25 uses a 5 x 3 grid on the Genmitsu, whose profile records a probe. Which probe command the space's own controller expects is as unknown as its bit-change command, so it too must come from the template; until then the manual steps are used. A map of another blank is worse than none. The limits are assumed.
+**Rationale.** UF-63 asks for the fallback without a probe, and SRC-19#p25 uses a 5 x 3 grid on a machine with a probe. Controllers differ in their probe command, so it must come from the template; without one, the manual steps are used. A map of another blank is worse than none. The limits are assumed.
 
```
