---
id: R-FEAT-028
title: Raise or engrave text and artwork
status: active
version: pending
rev: 1
page: REQ.FEAT
slot: reqs
order: 28
requires: [R-FEAT-027, R-FEAT-006]
source: [F-FEAT-11.AC1, F-FEAT-11.AC2, F-FEAT-11.C2]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, A-NAME-1, A-FILE-1]
design: [SCR-MODEL-14.E2, SCR-MODEL-14.E4, SCR-MODEL-14.E11, SCR-MODEL-14.E12, SCR-MODEL-14.I2, SCR-MODEL-14.S3, SCR-MODEL-14.A1]
hash: bb53e7017fd5
pins: [specification@0.21.3]
refs: [A-EVAL-1, A-FILE-1, A-NAME-1, A-UI-1]
---

C1: A-EVAL-1 MUST raise or sink closed outlines from text, a drawing or a sketch by a height or depth measured at right angles to the face.
C2: A-EVAL-1 MUST wrap outlines onto cylinders and cones without changing their lengths, and project them onto other curved faces.
C3: A-EVAL-1 MUST keep the inner parts of letters such as O and A open, and unite letters that overlap.
C4: A-FILE-1 MUST store text, font name, height and the outlines, and A-EVAL-1 MUST use the stored outlines when the font is missing.
C5: A-NAME-1 MUST give the raised or sunk faces of each text step a common role, so that they can have their own colour.
C6: A-UI-1 MUST warn when a stroke is thinner than the printer's nozzle or the chosen bit, and name the thinnest one.
C7: A-EVAL-1 MUST return an error when a depth goes through the body, unless Through is chosen.
C8: A-EVAL-1 MUST accept a shape that reaches past the edge of the face, and A-UI-1 MUST say "Runs over the edge of the face." then.
V1: The toaster's lettering and the panel labels are measured.
