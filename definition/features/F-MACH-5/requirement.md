---
id: F-MACH-5
title: Casting patterns
status: active
version: 0.2.0
rev: 0
page: FEAT.MACH
slot: features
order: 5
source: [SRC-15#p13, SRC-15#p21, SRC-15#p22, SRC-15#p26, SRC-15#p27, SRC-22#p9, SRC-22#p10, SRC-22#p11, SRC-22#p12, SRC-22#p14, SRC-22#p16, SRC-22#p19, SRC-22#p21]
requires: [F-MACH-4, F-FEAT-4, F-FAB-1, F-DRW-4]
hash: 3dcf7af65d3a
pins: [definition@0.10.2]
---

G1: A casting pattern is the part, but a little larger, tapered and thicker in places; made by hand it loses its link to the part.
C1: Could: a pattern is made from the finished part and stays linked to it (MX-11, TU-10).
C2: Must, if C1 is built: the member can always tell the finished part, the pattern and the as-cast part apart, and cannot change the pattern by mistake (UF-38).
C3: Could: draft is checked and added on the pattern only, with each result explained (MX-11, UF-39).
C4: Could: extra metal is added to machined faces, and small holes are left solid (MX-11).
C5: Could: the pattern is enlarged for shrinkage, from a value whose source is shown or that the space measured itself (MX-11, UF-40).
C6: Could: holes that would need a sand core are found, with the choice explained (MX-11, UF-41).
C7: Should: a mirrored copy of a cast part warns that it needs its own pattern (UF-44).
C8: Could: castings have a drawing title block with both cast and machined tolerances (UF-46).
AC1: Making a pattern of the side plate leaves the plate unchanged and gives a linked pattern to be printed (UC-1) (SRC-22#p9, step 7).
AC2: Trying to change the pattern directly is refused, and leads to the finished part (UC-1) (SRC-22#p9, step 7; UF-38).
AC3: After 2° of draft is added, no face is left without draft (UC-1) (SRC-22#p10, step 8).
AC4: With 2 mm of allowance the Ø22 bore becomes Ø18 in the casting, and the bolt holes are solid (UC-1) (SRC-22#p11, step 9).
AC5: For A356 the pattern is 1.3 % larger: 200 mm becomes 202.6 mm (UC-1) (SRC-22#p12, step 10).
AC6: The M5 hole in the plate's edge is found and set to drill after casting (UC-1) (SRC-22#p12, step 10).
AC7: Changing the finished plate changes the pattern and the as-cast part (UC-1) (SRC-22#p1).
AC8: Mirroring the cast plate gives a warning, rotating a copy does not (UC-2) (SRC-22#p16, step 14; UF-44).
N1: Casting has low priority: MX-11 and TU-10 are Could, and the plan cuts it first if time is short. UF-38 and UF-39 are Must only in the sense that casting may not ship without them.
N2: Split patterns and core prints, also named in MX-11, are in no planned stage. A member can split a pattern with F-FEAT-7.
