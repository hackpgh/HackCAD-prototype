---
id: A-PROF-1.CR-3
target: A-PROF-1
kind: clarification
version: pending
date: 2026-12-27
issue: "#373"
summary: "refactor (#373): cutting profiles, saws and printers are loaded by one loader; behaviour unchanged"
from: 432de869b75a
to: 8975762100cd
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,4 @@
 
+Cutting profiles, saws and printers are kept by their ID, and one loader puts their files into the list, layer by layer: a faulty file and a second file of a layer with the same ID are left out and reported with the reason, and an entry of a later layer takes the place of the one with its ID. The built-in files go through the same loader, where a fault is a fault of the build (#373).
+
 Adding a project type or a machine is therefore a data file, not code.
```
