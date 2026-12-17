---
id: R-ELEC-039
title: Board from a photo
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 39
source: [F-ELEC-7.C6, F-ELEC-7.AC7, SRC-15#p23, SRC-23#p13]
requires: [R-ELEC-025]
constrained_by: [A-UI-1, A-ELEC-1]
design: [DLG-ELEC-07.E5, DLG-ELEC-07.E6, DLG-ELEC-07.E7, DLG-ELEC-07.E8, DLG-ELEC-07.S2, DLG-ELEC-07.S3, DLG-ELEC-07.I3]
hash: 5a77af0b90c9
pins: [specification@0.10.28]
---

C1: A-UI-1 MUST open JPEG and PNG photos, and HEIC where the operating system can read it, turned upright by their own orientation mark.
C2: A-ELEC-1 MUST take the scale from a line drawn on the ruler and the length typed for it, and refuse tracing before that.
C3: A-ELEC-1 MUST turn the traced outline, holes and ports into the measurements of a reference board, with edges within 2° of level or upright made exactly so.
C4: A-ELEC-1 MUST scale everything traced by the true length of the board when it is typed, so that the board has exactly that length.
C5: A-UI-1 MUST warn when ruler and typed length disagree by more than 3%, and use the typed length.
C6: A-ELEC-1 MUST leave the photo out of the project unless the member asks to keep it.
V1: A board traced as 98.6 mm and typed as 100 mm is 100.00 mm long, and its holes have moved by the same proportion.
