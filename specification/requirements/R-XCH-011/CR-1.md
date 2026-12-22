---
id: R-XCH-011.CR-1
target: R-XCH-011
kind: correction
version: 0.20.15
date: 2026-12-22
issue: "#71"
summary: "as built (#71): group IDs from the profile's layer names, made safe for XML; circles as circle, other contours one path each; engraved recesses filled even-odd, an engraved open line a hairline"
from: e6f05fe499ed
to: 009223563ec6
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Verification.** GoogleTest with an SVG parser.
+
+**As built (#71).** Each operation's group has its layer name from the profile as ID, made safe for XML, and two operations on the same layer share one group. A circle is written as `circle`, other contours as one `path` each with arcs as `A` commands and other curves as cubic curves. Engraved recesses of a face are filled areas (even-odd, so islands stay open); an engraved open line cannot be filled and is written as a hairline in the engrave colour. Width and height are written with up to six decimals and never as 0.
```
