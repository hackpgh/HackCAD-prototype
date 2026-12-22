---
id: UC-MODEL-02
title: Recover from a step that cannot be rebuilt
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
persona: all
serves: [F-HIST-2, F-HIST-1]
realizes: [F-HIST-2.UC-2, F-HIST-2.UC-3]
satisfies: [F-HIST-2.AC3, F-HIST-2.AC4, F-HIST-2.AC5, F-HIST-2.AC6, F-HIST-2.AC7]
screens: [SCR-MODEL-01, SCR-MODEL-02, DLG-MODEL-01]
flow: FL-MODEL-02
source: [SRC-15#p9 UC-10, SRC-16#p13, SRC-16#p14]
hash: 9ee4ca862296
pins: [definition@0.11.2, design@0.16.15]
---

G1: Get back to a working model after an edit broke a later step.
P1: A part has a step that failed, or a step whose face or edge was matched by likeness.
T1: The step turns red (failed) or gets an amber mark (likely match) in the History bar (SCR-MODEL-02).
S1: The member sees that the viewport still shows the last good model, with the banner "Showing the last good model" (SCR-MODEL-01).
S2: The member clicks the red step; the error coach (DLG-MODEL-01) names the problem and its cause in one sentence each.
S3: The member clicks the first button, a value that works, for example "Try 1.5 mm".
S4: The step and the steps after it are rebuilt; the red mark and the banner disappear.
X1: S2 — a face or edge is missing → the coach says which one and highlights the closest match; the member clicks "Use this one" or picks another in the viewport.
X2: S2 — the mark is amber, not red → the coach says "This edge was matched by likeness" with "Looks right" and "Pick another".
X3: S3 — the suggested value is not wanted → Edit opens the step's panel.
X4: S3 — the member wants to continue without the step → Suppress skips it and the later steps build.
X5: S3 — the member regrets the edit that caused it → Undo takes back that edit.
X6: S4 — a later step now fails → it turns red and the coach moves on to it.
O1: The model is built to the end of the history, or the member has deliberately suppressed the step; every choice is one step in undo.
