---
id: A-KERN-1.CR-3
target: A-KERN-1
kind: correction
version: 0.20.8
date: 2026-12-21
issue: "#306"
summary: "as built (#306): a shape kept as text in the project is read by HackCAD's own checked reader, never by the kernel's; a damaged one makes its step say so and the project opens"
from: 39384ba52143
to: 24418e9f0bab
---

## Clauses

@ K6 insert after K5
+ A shape kept as text MUST be read by HackCAD's own checked reader, never by the kernel's, and a text that is not a consistent shape MUST be returned as an error, whatever it holds

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 Kernel failures on fillets and booleans are a known high risk (SRC-15#p61), so each operation catches OCCT exceptions, checks that the result is valid, retries with a wider tolerance where that is safe, and otherwise returns a reason the user can act on, such as the largest fillet radius that still works.
+
+Catching exceptions is not enough for stored shapes: the kernel's reader of its own text format trusts every count, reference and number, and a damaged text ends the process with an invalid memory access (#306). `shape_read.*`, `shape_words.*` and `shape_sound.*` therefore read that format themselves: counts are bounded by the text that is left, a shape refers only to earlier shapes, nesting and numbers have limits, and edges, corners and faces must fit together before any other operation sees the shape. A second process for each shape was weighed and rejected, because the app would still have to read what that process sends back, and every rebuild would wait for it.
```
