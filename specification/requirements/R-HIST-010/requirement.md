---
id: R-HIST-010
title: Explain a failed step and offer fixes that work
status: active
version: 0.2.0
rev: 0
page: REQ.HIST
slot: reqs
order: 10
requires: [R-HIST-003, R-HIST-006]
source: [F-HIST-2.AC6, F-HIST-2.AC4, F-HIST-2.AC7]
constrained_by: [A-HELP-1, A-EVAL-1, A-KERN-1, A-UI-1]
design: [DLG-MODEL-01.E1, DLG-MODEL-01.E2, DLG-MODEL-01.E3, DLG-MODEL-01.E4, DLG-MODEL-01.E5, DLG-MODEL-01.E6, DLG-MODEL-01.S1, DLG-MODEL-01.S6, DLG-MODEL-01.I1, DLG-MODEL-01.I3, UXR-MODEL-002.C2]
hash: e637946a56d6
pins: [specification@0.19.16]
---

C1: A-HELP-1 MUST turn every error code of a step into one sentence that names the step and one that gives the cause with the measured values in the project's units.
C2: A-EVAL-1 MUST look for the largest working value when a single size (radius, distance, wall, depth) is too large, by testing at most 8 values in the background within 2 s.
C3: A-EVAL-1 MUST round the value found down to the display precision of the project and build the step with it once before it is offered.
C4: A-HELP-1 MUST offer, in this order, the working value or another repair for the code, Edit, Suppress and Undo last change.
C5: A-HELP-1 MUST offer a chamfer in place of a fillet that cannot be built at any size.
C6: A-HELP-1 MUST fall back to "This step could not be built" with Edit, Suppress and Undo for a code without a text, and write the kernel's message to the log only.
C7: A-UI-1 MUST show the card beside the step without blocking the window, and move to the next failed step when a fix makes another one fail.
V1: Every error code has a text, and every offered value builds.
