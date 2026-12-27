---
id: F-FAB-1
title: Fabrication process per part
status: active
version: 0.12.3
rev: 2
page: FEAT.FAB
slot: features
order: 1
source: [SRC-15#p13, SRC-15#p20, SRC-15#p21, SRC-15#p29, SRC-15#p46, SRC-18#p29, SRC-23#p17, SRC-22#p20]
requires: [F-LIB-2, F-FEAT-1]
hash: 2613fe151a27
pins: [definition@0.12.1]
refs: [F-ASM-3, UC-1, UC-2]
---

G1: Real projects mix plywood, laser-cut panels, prints and bought parts, and each shop needs only its own files.
C1: Must: every body says how it is made: print, cut, laser, CNC, cast, bought or ref (MX-1, TU-2).
C2: Must: a ref body is checked for clearance but never appears in a bill of materials or an export (TU-2), unless the member picks that one body and exports it alone.
C3: Must: exports, plans and the bill of materials are grouped by process (MX-1).
C4: Could: the list of parts can be narrowed to one process (UF-66).
AC1: In the mill stand, each body shows its process, and the member can change it for all selected bodies in one undoable step; a body inserted as Reference or Footprint keeps its process, which only Insert as changes (UC-1) (SRC-23#p9, step 8).
AC2: Exporting the mill stand by process gives four groups, Cut, Laser, Print and Electronics, each in its own folder under mill-stand (UC-2) (SRC-23#p17, step 16).
AC3: The mill itself, a ref body, is in none of the groups and not in the bill of materials, but still reports an overlap; a bought body is in none of the exported files either, unless picked and exported alone, and stays in the bill of materials (UC-2) (SRC-23#p4, step 3; SRC-23#p16, step 15).
AC4: Choosing CNC, print or bought as a filter leaves only those parts in the list (UC-1) (UF-66).
AC5: A new body starts with the process of its project type: cut for Woodworking, print for 3D print and Electronics, CNC for Machining; a library part inserted as a part has its library entry's (bought when the entry names none, except a member's own part, which then follows the project type), and a split, pattern or mirrored body that of the body it came from (UC-1).
N1: The names of the seven processes follow SRC-15#p21 and SRC-18#p29. SRC-16#p9 lists an older set (wood shop, metal shop, purchased), which is not used.
N2: The bill of materials itself belongs to F-ASM-3.
