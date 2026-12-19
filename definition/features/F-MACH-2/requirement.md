---
id: F-MACH-2
title: Tolerances and ISO 286 fits
status: active
version: 0.2.0
rev: 0
page: FEAT.MACH
slot: features
order: 2
source: [SRC-15#p8, SRC-15#p20, SRC-16#p24, SRC-22#p8, SRC-22#p15]
requires: [F-SKT-8, F-FEAT-5]
hash: fc0013f0c1e2
pins: [definition@0.8.0]
---

G1: "22 mm" does not say whether a bearing must slide in or be pressed in; the shop needs the allowed range.
C1: Must: any dimension can carry a tolerance, as plus and minus or as two limits (MC-2).
C2: Must: a hole or a shaft can be given an ISO 286 fit, such as H7 or g6, and the app works out its limits (MC-2).
C3: Must: fits can be chosen by what the parts should do, without knowing the codes.
AC1: A 22 mm bore with H7 shows limits of 22.000 and 22.021 mm (UC-1) (SRC-22#p8, step 6; SRC-22#p15, step 13).
AC2: A hole and shaft given H7/g6 show their limits and the smallest and largest gap between them (UC-1) (MC-2).
AC3: A member who wants a sliding fit finds it by that word and sees the code beside it (UC-1) (UX pattern, SRC-16#p32).
AC4: Tolerances stay with their dimensions through edits, and appear on the drawing (UC-1) (SRC-22#p19, step 17).
N1: These are fits for machining, in hundredths of a millimetre. Gaps for printed parts belong to F-FEAT-8 and F-PRT-1.
