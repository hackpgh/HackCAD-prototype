---
id: SCR-SHELL-06.CR-3
target: SCR-SHELL-06
kind: revision
version: 0.4.3
date: 2026-12-14
issue: 36
summary: "bottom view mockup: FRONT at the top and BACK at the bottom, as R-VIEW-004.C2 flips the part about the X axis (#36)"
pins: [definition@0.3.0]
from: f5e83f7e1af5
to: b65fe6b898f1
---

## Clauses

(none)

## Files

```diff
--- a/viewport.svg
+++ b/viewport.svg
@@ -9,3 +9,3 @@
 <circle cx="496" cy="381" r="6" fill="#f7f8fa" stroke="#6b7278" stroke-width="1.3"/>
-<g font-weight="700" font-size="14" letter-spacing="1" fill="#1f6fd0" text-anchor="middle"><text x="440" y="98">BACK</text><text x="440" y="562">FRONT</text></g>
+<g font-weight="700" font-size="14" letter-spacing="1" fill="#1f6fd0" text-anchor="middle"><text x="440" y="98">FRONT</text><text x="440" y="562">BACK</text></g>
 <circle cx="486" cy="557" r="13" fill="#e8590c" stroke="#fff" stroke-width="2"/><text x="486" y="562" text-anchor="middle" font-size="13" fill="#fff" font-weight="700">5</text>
```
