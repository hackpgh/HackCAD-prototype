---
id: M-ASM-1.CR-1
target: M-ASM-1
kind: correction
version: pending
date: 2026-12-28
issue: "#102"
summary: "as built (#102): twelve numbers for the place, a name, the parent is the sub-assembly itself and not a placing of it, size is that of the part; grounded and placement rules not built"
from: 2b2092985e29
to: a7e3cfa77bc5
---

## Clauses

@ F2 replace
- source: SourceRef — part, library snapshot, board, linked file or sub-assembly, by ID
+ source: SourceRef — a part of the project, also one that came from the library, or a sub-assembly, by ID; a board or a linked file is kept and shown as missing until these can be placed
@ F3 edit
~ size: string · optional — [-row-]{+not used so far: an instance has the size+} of [-the-]{+its+} [-library-]{+part, and another+} size [-table-]{+is another part+}
@ F4 replace
- mode: enum — reference, part or footprint
+ mode: enum — part, reference or footprint; footprint is kept but not offered for a placed part yet
@ F5 edit
~ transform: Transform — position and rotation in its [-parent-]{+parent, as twelve numbers: the three rows of the turn, then the shift in mm+}
@ F6 edit
~ grounded: bool — fixed in space, the starting point of the [-assembly-]{+assembly; comes with the joints+}
@ F8 edit
~ hidden: bool — not [-drawn-]{+drawn, but still exported+}
@ F9 insert after F8
+ name: string — for example "Y rail"
@ R1 replace
- parent: → M-ASM-1 (0..1) — the sub-assembly it belongs to
+ parent: → M-ASM-1 (0..1) — the sub-assembly it belongs to, by the ID of the sub-assembly and not of one of its placings; none for the assembly of the project

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1,5 @@
-One placed copy of something: a part, a library item, a board, a linked file or a sub-assembly. It stores where it sits and how it was inserted, never the geometry (SRC-15#p45, SRC-15#p47). Flat positioning rules such as "centre on the case window" are kept here too, with the direction they act in: the case drives the part, or the part drives the case (SRC-15#p48).
+One placed copy of something: a part, a library item, a board, a linked file or a sub-assembly. It stores where it sits and how it was inserted, never the geometry (SRC-15#p45, SRC-15#p47).
+
+A sub-assembly has an ID and a name of its own, and its members name it as their parent. Placing it again adds one instance, and what is changed in it changes at every place. A part in it is then seen more than once, and each of these is told by its way there, such as `inst-4/inst-2`; a face on it is that way and the name that the face has in the part.
+
+ Flat positioning rules such as "centre on the case window" are kept here too, with the direction they act in: the case drives the part, or the part drives the case (SRC-15#p48).
```
