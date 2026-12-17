---
id: R-APP-007.CR-3
target: R-APP-007
kind: correction
version: 0.10.25
date: 2026-12-17
issue: "#217"
summary: "as built (#217): TC-2 judges the 5 ms in optimised builds; builds with sanitizers or without optimisation and WebAssembly are held to half of a change that waits for its copy"
from: 46f7efbece6f
to: c3035f272a76
---

## Clauses

(none)

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -12,2 +12,2 @@
 
-In the iPadOS simulator the times are printed and not judged, since they say nothing about an iPad; everything else is checked there too.
+The 5 ms are judged in the optimised builds that members get. A build with sanitizers or without optimisation, and the WebAssembly build of the core run under Node, are held instead to half of the change that waits for its copy: their own slowness and pauses (6 to 13 ms in some runs with the sanitizers on Linux, 15 to 38 ms in every WebAssembly run, see #218) are not those of the app on a computer, but a copy that holds up the window still fails. In the iPadOS simulator the times are printed and not judged, since they say nothing about an iPad; everything else is checked there too.
```
