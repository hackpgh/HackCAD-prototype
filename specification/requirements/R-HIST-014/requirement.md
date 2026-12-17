---
id: R-HIST-014
title: List the steps built on an open sketch
status: active
version: 0.2.0
rev: 0
page: REQ.HIST
slot: reqs
order: 14
requires: [R-HIST-013, R-HIST-009, R-HIST-010]
source: [F-HIST-4.AC2, F-HIST-4.AC3]
constrained_by: [A-UI-1, A-EVAL-1, A-HELP-1, M-SKT-1, A-DOC-1]
design: [SCR-MODEL-04.E4, SCR-MODEL-04.E5, SCR-MODEL-04.S2, SCR-MODEL-04.S3, SCR-MODEL-04.S6, SCR-MODEL-04.I4]
hash: ecdf0de58e70
pins: [specification@0.10.15]
---

C1: A-UI-1 MUST show a Used by strip under the toolbar while an open sketch feeds at least one later step, with one chip per step that depends on it directly or through other steps, in build order.
C2: A-UI-1 MUST open the panel of a step when its chip is clicked, keep the sketch open behind it, and return to the sketch when the panel closes.
C3: A-UI-1 MUST turn the chip of a failed step red with a triangle and a one-line reason, and the chips of steps not built grey.
C4: A-DOC-1 MUST accept every valid change of the sketch although it makes later steps fail.
C5: A-UI-1 MUST show a spinner on the chips whose steps are being rebuilt.
C6: A-UI-1 MUST end the strip with "+n" when not all chips fit, and list the rest on a click.
V1: A sketch edit that breaks the shell is kept, and the chip carries the reason.
