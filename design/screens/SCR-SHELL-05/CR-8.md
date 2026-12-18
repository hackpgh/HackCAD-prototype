---
id: SCR-SHELL-05.CR-8
target: SCR-SHELL-05
kind: revision
version: 0.11.0
date: 2026-12-18
issue: 243
summary: "SRC-38 (#243): common tools first in the Model set (E2), the type's own go into More first (S4), All crafts begins with them (I8)"
pins: [definition@0.5.1]
from: 4ae81c9236a2
to: 65b3328edf9a
---

## Clauses

@ meta.serves
- [F-TYPE-3 (E1 E2 E7 S4 S5 I2 I3 I6 I7 A3), F-TYPE-5 (E3 E4 E5 E6 S2 S3 I4 I5), F-APP-5 (A4)]
+ [F-TYPE-1 (E2 S4), F-TYPE-3 (E1 E2 E7 S4 S5 I2 I3 I6 I7 A3), F-TYPE-5 (E3 E4 E5 E6 S2 S3 I4 I5), F-APP-5 (A4)]
@ meta.satisfies
- [F-TYPE-3.AC2, F-TYPE-3.AC4, F-TYPE-3.AC6, F-TYPE-5.AC1, F-TYPE-5.AC2, F-TYPE-5.AC3, F-APP-5.AC7]
+ [F-TYPE-1.AC6, F-TYPE-3.AC2, F-TYPE-3.AC4, F-TYPE-3.AC6, F-TYPE-5.AC1, F-TYPE-5.AC2, F-TYPE-5.AC3, F-APP-5.AC7]
@ meta.source
- [SRC-16#p33, SRC-16#p8, SRC-28#p21, SRC-28#p22, SRC-15#p23, SRC-15#p33, SRC-34]
+ [SRC-16#p33, SRC-16#p8, SRC-28#p21, SRC-28#p22, SRC-15#p23, SRC-15#p33, SRC-34, SRC-38]
@ E2 replace
- Tools of the current set | the selection and the type profile | only those that apply; a separator between groups
+ Tools of the current set | the selection, the common tools and the type profile | only those that apply; in the Model set first the common tools, Sketch, Extrude, Revolve, Sweep, Loft, Fillet and chamfer, Hole, Pattern, Combine, Measure, then the type's own, such as Cut from stock, Joinery, Arrange and Exploded view in Woodworking, each once; a separator between groups
@ S4 edit
~ state too many tools for the width: → the tools of open groups that do not fit move into a "More ▾" menu at the right, last group first, {+and in the Model set the type's own tools before any common tool, +}in a submenu per group; the names of shrunk groups get shorter first, with "…" and the number kept; no header and no active tool ever moves into it
@ I8 insert after I5
+ with "Show all tools" on, the first group, All crafts, begins with the common tools in the order of E2

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -11 +11,3 @@
 **Pictures of the tools.** Each tool has its picture in this folder, drawn on the 56 x 40 sheet that the app draws them from (`tool-extrude.svg` and so on). Revolve (a turned leg with an arrow round its axis), Sweep (a bent pipe along its path) and Loft (a circle blended into a square) were added as built (#30).
+
+**Common tools first (SRC-38).** The developer found Extrude, Sketch, Fillet and Pattern behind Show all tools in a Woodworking project: Revolve, Sweep and Loft were in no woodworking list, and the woodworking tools came first, so in a narrow window the basic ones went into More. The basic modelling tools are now one common list ahead of every type's own tools, and they are the last to go into More.
```
