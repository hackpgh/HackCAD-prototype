---
id: F-ASM-3
title: Explode, interference, BOM by process and printed BOM
status: active
version: 0.12.1
rev: 1
page: FEAT.ASM
slot: features
order: 3
source: [SRC-15#p17, SRC-15#p29, SRC-18#p28, SRC-18#p29, SRC-19#p22, SRC-19#p26, SRC-23#p16, SRC-26#p14, SRC-27#p24, SRC-22#p20]
requires: [F-ASM-2, F-FAB-1]
hash: 004f96a90b7a
refs: [F-FAB-1, UC-1, UC-2, UC-3]
pins: [definition@0.12.4]
---

G1: A member finds parts that do not fit before making them, and leaves with one list of what to make and buy.
C1: The assembly can be spread apart along its joints to show the build order (SRC-18#p28, Should).
C2: Overlapping parts are listed and shown, with overlaps intended by a press fit listed apart (AS-3, Should).
C3: The bill of materials groups parts by how they are obtained, with cut lengths and cable lengths, and prints on one page with the cut list (AS-3, Should; SRC-27#p24, step 23).
C4: The model tree can be filtered by process (UF-66, Could).
AC1: The handheld's nine bodies are checked, 0 collisions are reported, and the tightest gap is given as 0.2 mm (SRC-19#p22, step 19) (UC-1).
AC2: With every drawer open and the mill's travel envelope shown, the check reports no overlaps and the pod's 1.4 in distance from the envelope (SRC-23#p16, step 15) (UC-1).
AC3: The camera slider's list fits one page, grouped as print, cut and buy, with the 600 mm rail on the cut list (SRC-27#p24, step 23) (UC-2).
AC4: Reference parts never appear in the list (UC-2).
AC5: Filtering the tree to bought parts hides the rest without changing the model (UC-3).
N1: The filter by process of C4 and AC5 is the same one as F-FAB-1.C4, not a second filter.
