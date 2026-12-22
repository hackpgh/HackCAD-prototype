---
id: R-XCH-013.CR-1
target: R-XCH-013
kind: correction
version: 0.20.15
date: 2026-12-22
issue: "#71"
summary: "as built (#71): profile files in data/cutting and the space's cutting folder; open lines with a gap proposed Cut, other lines Engrave; choices kept in the app's settings per project and face or sketch"
from: 738e6e3b1e2f
to: 04b412e06f24
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -7 +7,3 @@
 **Verification.** GoogleTest with the panel, and a real cut.
+
+**As built (#71).** The built-in profiles are `data/cutting/hackpgh-laser.json` and `plain.json`; a space adds or replaces them with `.json` files in the `cutting` folder of its shared folder, read on a background thread for a short time, and a faulty file is skipped and named in the profile's tip. Open lines that have a gap are proposed Cut, because they were meant to close; other open lines are proposed Engrave wherever they lie, and engraved recesses of a face Engrave. The choices are kept in the app's settings on this computer, for each project file and each face or sketch, not in the project; the profile of the last cutting file of any project is proposed for a project that has none.
```
