---
id: F-DRW-1
title: Drawing sheets and projected views
status: active
version: 0.11.2
rev: 1
page: FEAT.DRW
slot: features
order: 1
source: [SRC-15#p11, SRC-15#p18, SRC-15#p41, SRC-16#p17, SRC-20#p16, SRC-20#p17]
requires: [F-FEAT-1, F-SKT-8]
hash: cdf65cdfb9f7
pins: [definition@0.8.0]
refs: [UC-05, UC-1, UC-2]
---

G1: Members need a paper drawing they can take to the bench, and drawing the views by hand from a 3D model is slow and goes out of date.
C1: Must: a part or an assembly becomes a sheet with projected views, hidden lines, dimensions and a title block (VW-2).
C2: Must: the member chooses the sheet size and first- or third-angle projection.
C3: Must: views are at true scale, and the scale is written on the sheet.
C4: Must: dimensions are added by clicking edges, and stay attached when the model changes.
C5: Must: the sheet follows the model without being redrawn.
C6: Must: sheets always use the Standard dimension style, whatever style the member models in.
AC1: A member makes a sheet of a bracket with front, top, right and isometric views in one action (UC-1) (SRC-15#p11, UC-05 step 2).
AC2: For the router table top, the sheet shows top, bottom and isometric views on Letter at 1:4 (UC-1) (SRC-20#p16, step 14; SRC-20#p17, step 15).
AC3: Edges hidden behind the part are drawn dashed, and visible edges solid (UC-1).
AC4: After the model changes, the same sheet shows the new shape, and its dimensions show the new values on the same edges (UC-2).
AC5: A dimension whose edge is gone is shown for review and not removed silently (UC-2) (SRC-16#p18).
AC6: The title block is filled in from what the project already knows (UC-1) (SRC-15#p11, UC-05 step 4).
AC7: A new sheet offers A4, A3, Letter and Tabloid, picks a scale that fits and a template, and shows front, top, right and isometric views (UC-1).
