---
id: M-CAM-1.CR-1
target: M-CAM-1
kind: revision
version: 0.3.0
date: 2026-12-14
summary: The Genmitsu is out of scope until its controller exists (SRC-32)
from: 18b2c8ecfd7e
to: 61633a86cb96
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1 @@
-A CNC machine in the space: how far it travels, how fast, how it changes tools and which G-code it reads (SRC-15#p55-57). Travel can be unknown, as for the Genmitsu today; then the machine can be chosen for planning but not posted to. The Genmitsu changes tools inside a job and re-measures Z with a bitsetter (SRC-31).
+A CNC machine in the space: how far it travels, how fast, how it changes tools and which G-code it reads (SRC-15#p55-57). Travel can be unknown; then the machine can be chosen for planning but not posted to. Some machines change tools inside a job and re-measure Z with a bitsetter.
```
