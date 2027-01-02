---
id: R-ELEC-039
title: Board from a photo
status: active
version: pending
rev: 2
page: REQ.ELEC
slot: reqs
order: 39
source: [F-ELEC-7.C6, F-ELEC-7.AC7, SRC-15#p23, SRC-23#p13]
requires: [R-ELEC-025]
constrained_by: [A-UI-1, A-ELEC-1]
design: [DLG-ELEC-07.E5, DLG-ELEC-07.E6, DLG-ELEC-07.E7, DLG-ELEC-07.E8, DLG-ELEC-07.S2, DLG-ELEC-07.S3, DLG-ELEC-07.I3, DLG-ELEC-07.E9, DLG-ELEC-07.S4, DLG-ELEC-07.A2]
hash: 25ad3fdcf2c8
pins: [specification@0.21.4]
refs: [A-ELEC-1, A-UI-1]
---

C1: A-UI-1 MUST open PNG photos, JPEG where Qt or the operating system can read it, and HEIC where the operating system can, turned upright by their own orientation mark, and judge a file by its content and not by its name.
C2: A-ELEC-1 MUST take the scale from a line drawn on the ruler and the length typed for it, and refuse tracing before that.
C3: A-ELEC-1 MUST turn the traced outline, holes and ports into the measurements of a reference board, with edges within 2° of level or upright made exactly so; a board that lies turned on the photo is turned back, and corners that are not square to within 2° are refused with the edge that leans.
C4: A-ELEC-1 MUST scale everything traced by the true length of the board when it is typed, so that the board has exactly that length.
C5: A-UI-1 MUST warn when ruler and typed length disagree by more than 3%, and use the typed length.
C6: A-ELEC-1 MUST leave the photo out of the project unless the member asks to keep it.
C7: A-UI-1 MUST read photos beside the window, so that it never blocks and reading can be cancelled, at a longest edge of at most 2400 pixels, and refuse in plain words a file that is no photo, is damaged or cut off, has more than 100 MB or 64 megapixels, or takes longer than 30 seconds.
C8: A-UI-1 MUST store a photo that is kept as a new picture, upright and without place, date, device, other texts or colour profile of the original, say so beside the choice, and never store the name or the path of the file.
V1: A board traced as 98.6 mm and typed as 100 mm is 100.00 mm long, and its holes have moved by the same proportion.
