---
id: R-WOOD-004.CR-1
target: R-WOOD-004
kind: revision
version: pending
date: 2026-12-26
issue: "#75"
summary: "as built (#75): cut from stock with grain, live arrow, and kerf and grain from the space's saw profile"
from: 646cde4aaf38
to: 7ed58c53f965
---

## Clauses

@ C3 edit
~ A-DOC-1 MUST store the grain{+ on the cut step+} as one of the part's own directions,{+ length or width,+} so that it turns with the part; the default is the sheet's or board's grain where the part was drawn.
@ C4 edit
~ A-PROF-1 MUST provide a saw profile with a kerf and a keep-grain setting, shipped as "Table saw" with 1/8 in and keep grain on, which a space can [-change.-]{+change with a file of the same ID in the folder `saws` of its shared folder; a file with a fault is left out and named.+}

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -10,2 +10,2 @@
 **when** each is active and the panel opens,
-**then** the field reads 1/8 in, then 3/32 in, and hovering it shows one line of explanation.
+**then** the saw cut line reads 1/8 in, then 3/32 in, and hovering it shows one line of explanation.
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,5 @@
 
-**Rationale.** "Along width" was ambiguous before the part existed (SRC-20#p27, UF-29). The 1/8 in kerf is from SRC-23#p18.
+**Rationale.** "Along width" was ambiguous before the part existed (SRC-20#p27, UF-29). The 1/8 in kerf is from SRC-23#p18; a maker gives 0.126 in for a general-purpose table-saw blade (Freud P410, checked 2026-12-26). Thin-kerf blades take 0.083 to 0.106 in (Freud LU83R010 and its other sizes), so a space with one sets its own value.
+
+**As built (#75).** The panel shows kerf and grain handling as lines, not as fields: they are changed in the space's profile. The space folder is read beside the window for at most two seconds; without it the shipped saw counts. The step keeps a copy of the saw. Only the profile with the ID `table-saw` is used.
 
```
