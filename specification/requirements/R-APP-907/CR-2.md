---
id: R-APP-907.CR-2
target: R-APP-907
kind: correction
version: 0.6.1
date: 2026-12-14
issue: "#10"
summary: "as built (#10): a step also fails when more than 64 pixels of one 32 x 32 square differ, so a moved button is caught; a baseline taken with another Qt, graphics device or font is not comparable (C9, TC-5); TC-2 compares with an empty view; the text cursor does not blink. CR-1 holds most of this under the summary meant for R-APP-906"
from: 9ffa0ec829de
to: adcdea02773a
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,2 @@
 
-**Verification.** Small changes inside the tolerance pass and larger ones fail, with all three pictures kept. Missing baselines are listed. Only the accept command changes a baseline.
+**Verification.** Small changes inside the tolerance pass and larger ones fail, with all three pictures kept; a run of the same build passes again. Missing baselines are listed, and so are baselines taken another way. Only the accept command changes a baseline.
```
