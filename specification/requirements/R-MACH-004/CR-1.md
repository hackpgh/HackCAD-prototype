---
id: R-MACH-004.CR-1
target: R-MACH-004
kind: correction
version: pending
date: 2026-12-28
issue: 86
summary: "as built (#86): the thread and tap drill sizes are checked against named sources, with their differences"
from: 41b0b8edeb34
to: 16d1a881694f
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -16,3 +16,3 @@
 
-**Rationale.** Diameters and pitches come from ISO 261 and ISO 262 (metric) and ASME B1.1 (UNC and UNF). Tap drills come from the common charts for about 75 % thread; they are recommendations and not part of those standards. All other sizes are **to verify against the standard** and a maker's tap chart when the data file is written. The range of sizes, three pitches and 1 mm are assumed.
+**Rationale.** Diameters and pitches were checked on 2026-12-28: metric ones against ISO 262:1998 and ISO 724:1993, read as the Indian Standards IS 4218-4 and IS 4218-3 that adopt them; UNC and UNF against the US handbook NBS H28 (1969), Part I, table A3.1. The edition of ASME B1.1 in force was not read. The metric tap drills are those of a published chart after ISO 2306:1972 (the standard itself was not read); a second chart agrees but for M12, 10.3 mm instead of 10.2. H28 names several drills for each inch thread; the one that the Unbrako guide and a second shop chart both give is used. They leave from 68 to 80 % of the thread and are recommendations. In steel a larger drill, about 50 %, is easier on the tap: type it as an own size. A drill point adds to the depth, so the warning counts the 118° point too. The range of sizes, three pitches and 1 mm are assumed. Metric fine threads are not in the list.
 
```
