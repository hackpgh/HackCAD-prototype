---
id: R-HIST-017.CR-1
target: R-HIST-017
kind: correction
version: 0.19.10
date: 2026-12-20
issue: "#35"
summary: "as built (#35): the Result / At this step switch in the banner reads the history pictures; the old outline is the lost edges; drags leave the rebuild waiting in the core; tests use a pocket in place of Shell; on release counts only the sketch's own rebuilds"
from: a8664cf64ade
to: 37ecefcf4936
---

## Clauses

(none)

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -8,6 +8,6 @@
 
-**Given** a sketch whose rebuild is delayed to 1,100 ms, then 1,200 ms, then 300 ms.
+**Given** Sketch 2 of the block of R-HIST-016 TC-1 open, with a pocket delayed to 1,100 ms, then 1,200 ms, then 300 ms.
 
-**When** a point is dragged with a pause and released; then it is dragged with a pause three more times.
+**When** a corner is dragged with a pause and released; then it is dragged with a pause and released three more times; then it is dragged to a pause; then, slow again, the sketch is closed and opened again.
 
-**Then** the first pause starts a rebuild and the hint appears after it ends. The second drag has no rebuild during its pause, only one on release. After two rebuilds of 300 ms the hint is gone and the next pause starts a rebuild again.
+**Then** the first pause starts a rebuild and the hint appears after it ends. The next drag has no rebuild during its pause, only one on release. After two rebuilds of 300 ms the hint is gone and the next pause starts a rebuild again. The sketch opened again starts with pauses.
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Verification.** A delay is added to one step in a test build; the toaster model is used for the performance check.
+
+**As built.** The time of a rebuild runs from the moment the open sketch asks for it until its bodies are in the view: the rebuild in the core and the fetch of its meshes. Only the rebuilds the sketch asked for count; a typed value or an undo does not change the pace. While on release, the hint bar starts with "Large part: it rebuilds when you let go", before the hint of the shapes, for every member whether or not the hints are on. The test slows a pocket cut by a second sketch with a probe of the core rather than a toaster model.
```
