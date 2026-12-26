---
id: F-FAB-1
title: Fabrication process per part
status: active
version: 0.2.0
rev: 0
page: FEAT.FAB
slot: features
order: 1
source: [SRC-15#p13, SRC-15#p20, SRC-15#p21, SRC-15#p29, SRC-15#p46, SRC-18#p29, SRC-23#p17, SRC-22#p20]
requires: [F-LIB-2, F-FEAT-1]
hash: fbf85cb46d7d
pins: [definition@0.12.1]
---

G1: Real projects mix plywood, laser-cut panels, prints and bought parts, and each shop needs only its own files.
C1: Must: every body says how it is made: print, cut, laser, CNC, cast, bought or ref (MX-1, TU-2).
C2: Must: a ref body is checked for clearance but never appears in a bill of materials or an export (TU-2).
C3: Must: exports, plans and the bill of materials are grouped by process (MX-1).
C4: Could: the list of parts can be narrowed to one process (UF-66).
AC1: In the mill stand, each body shows its process, and the member can change it in one action (UC-1) (SRC-23#p9, step 8).
AC2: Exporting the mill stand by process gives four groups, Cut, Laser, Print and Electronics, each in its own folder under mill-stand (UC-2) (SRC-23#p17, step 16).
AC3: The mill itself, a ref body, is in none of the groups and not in the bill of materials, but still reports an overlap (UC-2) (SRC-23#p4, step 3; SRC-23#p16, step 15).
AC4: Choosing CNC, print or bought as a filter leaves only those parts in the list (UC-1) (UF-66).
N1: The names of the seven processes follow SRC-15#p21 and SRC-18#p29. SRC-16#p9 lists an older set (wood shop, metal shop, purchased), which is not used.
N2: The bill of materials itself belongs to F-ASM-3.
<!-- file: prose.md -->
**Problem.** A mill stand is plywood, acrylic, printed boxes and bought drawer slides. The laser operator does not want the plywood parts, and nobody wants to cut out the mill that the stand is for.

**Change.** Every body carries a small label saying how it is made: print, cut, laser, CNC, cast, bought or ref. The label decides which tools apply, which export a body goes to, and where it is listed. Bodies marked ref, such as the mill, are only there to design around: they are checked for clearance and never made or listed. One export sorts everything into a folder per process.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Say how each part is made
---

**Actor:** a member with a mixed project. **Precondition:** bodies exist.

**Goal:** each part goes to the right shop.

**Outcome:** every body has a process, which can be seen, changed and used as a filter.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Hand each shop its own files
---

**Actor:** a member ready to make things. **Precondition:** every body has a process.

**Goal:** one set of files per machine or shop, without sorting by hand.

**Outcome:** a folder per process holding only that process's parts, and no reference bodies.
