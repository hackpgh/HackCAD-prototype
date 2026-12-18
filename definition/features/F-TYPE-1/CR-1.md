---
id: F-TYPE-1.CR-1
target: F-TYPE-1
kind: additive
version: 0.6.0
date: 2026-12-18
issue: 243
summary: "SRC-38 (#243): common modelling tools at hand in every type, ahead of the type's own (C6, AC6)"
from: e18ca5a61664
to: 9537d0b20982
---

## Clauses

@ meta.source
- [SRC-15#p4, SRC-15#p5, SRC-15#p6, SRC-15#p19, SRC-18#p29, SRC-18#p30]
+ [SRC-38, SRC-15#p4, SRC-15#p5, SRC-15#p6, SRC-15#p19, SRC-18#p29, SRC-18#p30]
@ C6 insert after C5
+ The common modelling tools, sketch, extrude, revolve, sweep, loft, fillet and chamfer, hole, pattern, combine and measure, are at hand in every type without showing all tools, ahead of the type's own tools (SRC-38). Must.
@ AC6 insert after AC5
+ In a new Woodworking project with nothing selected and all tools not shown, Sketch, Extrude, Revolve, Fillet, Hole and Pattern are offered before the woodworking tools, and the same tools are offered in a 3D print, Electronics and Machining project (UC-1). (SRC-38)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 **Done when.** A 3D print project opens empty in millimetres; a woodworking one opens in inch fractions with Lumber, Sheet goods and Hardware; switching the type changes no size or feature; and a tool from another type can be used in fewer than three actions (assumed).
+
+**Common tools (SRC-38).** Every craft draws and models with the same basic tools: sketch, extrude, revolve, sweep, loft, fillet and chamfer, hole, pattern, combine and measure. They are at hand in every type, first, and the type adds its own after them; only the tools of other crafts wait behind Show all tools.
```
