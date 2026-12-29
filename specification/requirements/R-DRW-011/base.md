---
id: R-DRW-011
title: Datums and basic geometric tolerances
status: active
version: 0.2.0
rev: 0
page: REQ.DRW
slot: reqs
order: 11
source: [F-DRW-4.C2, F-DRW-4.AC2, F-DRW-4.AC4]
constrained_by: [A-DRW-1, A-NAME-1, M-DRW-1]
design: [SCR-DRAW-01.E8, SCR-DRAW-01.S6]
requires: [R-DRW-004]
hash: ab99815bcb2d
pins: [specification@0.21.1]
---

C1: A-DRW-1 MUST let a face or the axis of a cylinder be a datum, lettered A, B, C and on in order, skipping I, O and Q, each letter used once per part.
C2: A-DRW-1 MUST offer flatness, circularity, perpendicularity, parallelism, position and runout, and refuse one that does not apply to the picked geometry: flatness on a plane only, circularity on a round face only.
C3: A-DRW-1 MUST require at least one datum for perpendicularity, parallelism, position and runout, and allow none for flatness and circularity.
C4: A-DRW-1 MUST draw the frame with the symbol, the value, with ⌀ before it for the position of an axis, and up to three datum letters.
C5: A-DRW-1 MUST refuse a value that is not greater than 0.
C6: A-DRW-1 MUST keep a frame whose face or datum is gone, shown in amber, and leave it out of exports until it is repaired.
V1: Each characteristic accepts and refuses the right geometry, and frames read and follow correctly.
<!-- file: TC-1.md -->
---
id: TC-1
title: What applies to what
verifies: [C2, C3, C5]
---

GoogleTest.

**Given** a plate with a bore and a datum A on its bottom,
**when** the test tries flatness on the top and on the bore, circularity on the bore and on the top, position of the bore without and with A, and flatness with value 0,
**then** the accepted ones are flatness on the top, circularity on the bore, and position with A; each refusal gives a reason.
<!-- file: TC-2.md -->
---
id: TC-2
title: Position of a bore
verifies: [C1, C4]
---

Qt Test.

**Given** the plate with datums placed on the bottom and on a long side,
**when** the test selects the bore, clicks Tolerance ▸ Position, types 0.1 and picks both datums,
**then** the datums are A and B and the frame reads ⌖ | ⌀0.1 | A | B.
<!-- file: TC-3.md -->
---
id: TC-3
title: A datum disappears
verifies: [C6]
---

GoogleTest.

**Given** that frame,
**when** the side of datum B is replaced so that its face no longer exists,
**then** the frame is amber, missing from the export, and whole again after B is put on another face.
<!-- file: prose.md -->
**Requirement.** A face, or the axis of a hole or shaft, can be a datum, labelled A, B, C and so on (I, O and Q are skipped). Six geometric tolerances are offered: flatness and circularity, which stand alone, and perpendicularity, parallelism, position and runout, which need at least one datum. Only those that make sense for the picked face can be chosen. The frame shows the symbol, the value (with ⌀ when the position of an axis is meant) and up to three datum letters. The value must be more than zero. If the face or a datum disappears, the frame turns amber and is left out of exports until it is repaired.

**Rationale.** MC-4 asks for "basic GD&T symbols" and is a Should; the set of six is assumed. Symbols and frames follow ASME Y14.5 (ISO 1101 uses the same ones).

**Verification.** GoogleTest for the rules; Qt Test for the panel.
