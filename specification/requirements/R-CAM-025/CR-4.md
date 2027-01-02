---
id: R-CAM-025.CR-4
target: R-CAM-025
kind: revision
version: pending
date: 2027-01-01
issue: "#101"
summary: "as built (#101): the probe block may name the probe depth and the probe feed"
from: 8e174567a69d
to: be358638841c
---

## Clauses

@ C3 edit
~ A-PROF-1 MUST allow only these named places: tool number, tool name, spindle speed, safe height, program name, units and wait [-time.-]{+time, and in the probe block alone probe depth and probe feed.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -3,3 +3,3 @@
 - The profile store must read a template as data with these blocks: start, end, spindle start, spindle stop, bit change, probe, and the file's extension, and must report a template with an unknown block or an unknown named place as invalid, with the line number.
-- The profile store must allow only these named places: tool number, tool name, spindle speed, safe height, program name, units and wait time.
+- The profile store must allow only these named places: tool number, tool name, spindle speed, safe height, program name, units and wait time, and in the probe block alone probe depth and probe feed.
 - The profile store must refuse a template whose start, end or spindle block moves X or Y, or in which any block changes units, or changes to incremental distance without changing back within the same block.
```
