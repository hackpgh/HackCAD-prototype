---
id: R-HIST-009
title: Reorder and suppress steps
status: active
version: 0.2.0
rev: 0
page: REQ.HIST
slot: reqs
order: 9
requires: [R-HIST-008, R-HIST-005]
source: [F-HIST-1.AC4, F-HIST-1.AC5, F-HIST-1.AC7, F-HIST-2.AC7]
constrained_by: [A-DOC-1, A-EVAL-1, A-UI-1, M-FEAT-1]
design: [SCR-MODEL-02.E4, SCR-MODEL-02.E8, SCR-MODEL-02.E9, SCR-MODEL-02.I5]
hash: b84d58bbf695
pins: [specification@0.10.28]
---

C1: A-EVAL-1 MUST report for each step the steps it depends on: those that made its sketch, plane, faces, edges, bodies or held parts.
C2: A-DOC-1 MUST refuse to move a step before a step it depends on, or behind a step that depends on it, and name both steps and what is used.
C3: A-DOC-1 MUST store suppression on the step, keep all its settings and references, and rebuild from that step.
C4: A-DOC-1 MUST make each move and each change of suppression one undo step, and treat several selected steps as one.
C5: A-UI-1 MUST show where a dragged step will land, in red where it is refused, with the reason in the hint bar.
C6: A-UI-1 MUST show a suppressed step grey with its name struck through.
C7: A-UI-1 MUST mark the steps that depend on the hovered one.
V1: Every pair of steps of a six-step part is swapped once and compared with the dependency list.
