---
id: R-CAM-035
title: Isolation cuts around copper
status: active
version: pending
rev: 6
page: REQ.CAM
slot: reqs
order: 35
source: [F-CAM-8.C1, F-CAM-8.C2, F-CAM-8.AC3, F-CAM-8.AC5]
constrained_by: [A-CAM-1, A-XCH-1, A-ELEC-1, A-UI-1]
design: [DLG-CAM-07.E1, DLG-CAM-07.E2, DLG-CAM-07.E3, DLG-CAM-07.E5, DLG-CAM-07.E6, DLG-CAM-07.S1, SCR-CAM-05.E1, SCR-CAM-05.E3, SCR-CAM-05.E4, SCR-CAM-05.E7, SCR-CAM-05.S1, SCR-CAM-05.A1]
requires: [R-CAM-014]
hash: 63d62d678fb6
pins: [specification@0.21.4]
refs: [A-CAM-1, A-UI-1]
---

C1: A-CAM-1 MUST accept copper, hole and outline layers from imported SVG or DXF files assigned to those roles, and SHOULD accept them from a board of the project.
C2: A-CAM-1 MUST refuse an outline that is open or crosses itself, and report it by layer and place.
C3: A-CAM-1 MUST work out the width of one pass as tip width + 2 x depth x tan(angle / 2).
C4: A-CAM-1 MUST cut the first pass so that its inner edge follows the copper, and further passes outwards with the chosen overlap, so that n passes clear w + (n - 1) x w x (1 - overlap); the defaults are 3 passes and 50%.
C5: A-CAM-1 MUST NOT remove copper that belongs to a trace or pad by more than 0.02 mm.
C6: A-CAM-1 MUST mark every gap between different nets that is narrower than one pass by more than 0.005 mm, with both widths; each separate piece of copper counts as a net.
C7: A-CAM-1 MUST leave such a gap uncut.
C8: A-CAM-1 MUST treat it as a finding that blocks posting.
C9: A-CAM-1 MUST offer an owned bit, or a smaller depth down to the copper's thickness plus 0.03 mm, that would fit the narrowest gap, if there is one.
C10: A-CAM-1 MUST refuse a depth less than the copper's thickness (0.035 mm by default) or greater than 0.5 mm.
C11: A-CAM-1 MUST name what a layer has and HackCAD does not read as drawn, by kind, count and the place of the first, and MUST refuse a copper layer in which that may be a filled shape, a clip path, a mask, a line of uneven width, a line that is stretched by a scale or as wide as the screen says, a style sheet in another file, a rule of a style sheet (named by its selector), a colour that it does not know or a path that ends at a mistake; it MUST name hidden things of a DXF file, and the number of texts that are left out of the holes and the outline, without refusing them.
C12: A-CAM-1 MUST refuse a copper layer with white over copper, however the file writes white, with the place, except a drill mark inside a pad, and MUST name the colours of a copper layer that has more than one, since all count as copper.
C13: A-CAM-1 MUST say that it cannot tell which way round the bottom is when the holes fit it both ways or there are none, MUST say so when none of the holes meets the copper of a side, and MUST show one side of the copper as seen from above.
C14: A-CAM-1 MUST warn when Z is not zeroed on the copper that the thickness of the blank has to be measured.
C15: A-UI-1 MUST say where the job is made and at the isolation that the dust of circuit board is harmful, and at the isolation that the blank has to lie flat, Z has to be zeroed on the copper, the tip has to be the one entered, the nets have to be tested with a meter, and that the files are not compared with the drawing.
C16: A-CAM-1 MUST say how it reads the lines of a copper layer that holds nothing but closed lines of 0.1 mm or more, with their width and the place of the first, as traces unless the member chooses edges, and MUST NOT make a job while all of them have one width of up to 0.5 mm and the member has not chosen whether they are traces or the edges of copper; rings around holes whose copper reaches the hole are pads, and nothing is asked about them.
V1: After isolation, every net is separated from its neighbours in the simulation, or the gap is named.
