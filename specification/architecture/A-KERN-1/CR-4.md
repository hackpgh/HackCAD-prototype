---
id: A-KERN-1.CR-4
target: A-KERN-1
kind: correction
version: pending
date: 2026-12-30
issue: 419
summary: "as built (#419): the first use of the kernel by several threads at once no longer crashes, and views made together have the lines of views made alone"
from: 24418e9f0bab
to: f8b08298ff08
---

## Clauses

@ K5 edit
~ Operations MUST be safe to call from several worker threads on separate [-shapes-]{+shapes, also as the first use of the kernel in the process, and MUST give each thread the result it would get alone+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -7 +7,3 @@
 Catching exceptions is not enough for stored shapes: the kernel's reader of its own text format trusts every count, reference and number, and a damaged text ends the process with an invalid memory access (#306). `shape_read.*`, `shape_words.*` and `shape_sound.*` therefore read that format themselves: counts are bounded by the text that is left, a shape refers only to earlier shapes, nesting and numbers have limits, and edges, corners and faces must fit together before any other operation sees the shape. A second process for each shape was weighed and rejected, because the app would still have to read what that process sends back, and every rebuild would wait for it.
+
+Open CASCADE also keeps some values that all threads share, without a lock (#419). What it makes on its first use is made once, before the first operation in the process, in the one function that every operation passes; the part of the hidden-line projection that writes such values each time runs for one view at a time. The implementation site lists the others that were found, and why they are left.
```
