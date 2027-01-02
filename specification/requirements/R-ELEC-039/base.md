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
pins: [specification@0.21.4]
---

C1: A-UI-1 MUST open JPEG and PNG photos, and HEIC where the operating system can read it, turned upright by their own orientation mark.
C2: A-ELEC-1 MUST take the scale from a line drawn on the ruler and the length typed for it, and refuse tracing before that.
C3: A-ELEC-1 MUST turn the traced outline, holes and ports into the measurements of a reference board, with edges within 2° of level or upright made exactly so.
C4: A-ELEC-1 MUST scale everything traced by the true length of the board when it is typed, so that the board has exactly that length.
C5: A-UI-1 MUST warn when ruler and typed length disagree by more than 3%, and use the typed length.
C6: A-ELEC-1 MUST leave the photo out of the project unless the member asks to keep it.
V1: A board traced as 98.6 mm and typed as 100 mm is 100.00 mm long, and its holes have moved by the same proportion.
<!-- file: TC-1.md -->
---
id: TC-1
title: Scale and true size
verifies: [C2, C3, C4]
---

GoogleTest.
Given a ruler line of 500 pixels typed as 50 mm, then one pixel is 0.1 mm; a trace before that is refused.
Given an outline of 986 × 690 pixels with one edge at 1.2° and a hole at (40, 40) pixels, when the true length is typed as 100 mm, then the board is 100.00 × 69.98 mm with square corners and the hole is at (4.06, 4.06) mm.
<!-- file: TC-2.md -->
---
id: TC-2
title: Trace a photo
verifies: [C1, C5, C6]
---

Qt Test.
Given a test photo stored sideways with an orientation mark, when it is opened, then it is upright.
When the ruler is marked, four corners, four holes and a port traced and the true length typed 5% larger than traced, then the tilt warning is shown and the board has the typed length.
When the project is saved, then its file does not contain the photo; with Keep the photo ticked it does.
<!-- file: prose.md -->
**Requirement.** A board can be traced from a phone photo taken from straight above with a ruler beside it. The member draws a line on the ruler and types its length, which sets the scale. Then the outline, holes and ports are traced over the photo. Edges that are nearly level or upright are straightened.

At the end the member types the board's true length. Everything is scaled to it: a board traced as 98.6 mm and typed as 100 mm becomes exactly 100 mm, with holes and ports in proportion. If ruler and typed length differ by more than 3%, the photo was probably tilted; a warning says so, and the typed length is used.

The result is a normal reference board whose numbers can still be changed. The photo is not kept in the project unless the member wants it.

**Rationale.** Not everyone has callipers at hand, and a photo is good enough for a first case when one true length corrects it (UF-07). The 2° and 3% limits are assumed.

**Verification.** Core tests scale a traced board. A shell test traces a generated test picture.
