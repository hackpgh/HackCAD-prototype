---
id: R-ASM-007
title: An inserted mount is its own step
status: active
version: 0.2.0
rev: 0
page: REQ.ASM
slot: reqs
order: 7
source: [F-ASM-2.AC5, F-ASM-2.C6]
constrained_by: [A-EVAL-1, A-LIB-1, A-ASM-1]
design: [SCR-ASM-01.I1]
requires: [R-ASM-001]
hash: df94dce3bc83
pins: [specification@0.20.18]
---

C1: A-EVAL-1 MUST add the mount as one step in the host's history, named after the part, such as "Motor mount", holding its holes and its added shapes.
C2: A-EVAL-1 MUST let the step be edited, turned off, reordered and deleted like any other, without removing the inserted part.
C3: A-EVAL-1 MUST move the mount with the part, as long as both stay on the same host.
C4: A-EVAL-1 MUST turn the mount off and say so when the part is deleted.
C5: A-EVAL-1 MUST offer to delete a mount whose part is gone.
C6: A-EVAL-1 MUST mark the step as failed with a reason, and leave the host unchanged, when the mount no longer fits it.
V1: Turning Motor mount off closes the shaft hole and removes the clip while the motor stays.
