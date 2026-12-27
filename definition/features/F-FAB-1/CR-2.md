---
id: F-FAB-1.CR-2
target: F-FAB-1
kind: clarification
version: 0.12.3
date: 2026-12-27
issue: 371
summary: "definition audit (#371): process of new, inserted and copied bodies, and bought bodies out of exports, as built"
from: ee87afcdac33
to: 2613fe151a27
---

## Clauses

@ AC1 edit
~ In the mill stand, each body shows its process, and the member can change it {+for all selected bodies +}in one [-action-]{+undoable step; a body inserted as Reference or Footprint keeps its process, which only Insert as changes+} (UC-1) (SRC-23#p9, step 8).
@ AC3 edit
~ The mill itself, a ref body, is in none of the groups and not in the bill of materials, but still reports an [-overlap-]{+overlap; a bought body is in none of the exported files either, unless picked and exported alone, and stays in the bill of materials+} (UC-2) (SRC-23#p4, step 3; SRC-23#p16, step 15).
@ AC5 insert after AC4
+ A new body starts with the process of its project type: cut for Woodworking, print for 3D print and Electronics, CNC for Machining; a library part inserted as a part has its library entry's (bought when the entry names none, except a member's own part, which then follows the project type), and a split, pattern or mirrored body that of the body it came from (UC-1).

## Files

(none)
