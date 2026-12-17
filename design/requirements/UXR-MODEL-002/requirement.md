---
id: UXR-MODEL-002
title: Problems are shown where they are
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
serves: [F-HIST-2, F-HIST-1]
satisfies: [F-HIST-2.AC7]
source: [SRC-15#p35, SRC-16#p6, SRC-16#p8]
hash: 9f90e0094afa
pins: [definition@0.4.5, design@0.8.10]
---

C1: A failed or doubtful step MUST be marked on the step itself and MUST NOT open a window that has to be closed.
C2: Every failure text MUST name the step, give the cause in one plain sentence and offer at least one action.
C3: Each state (failed, not built, likely match, suppressed, being edited) MUST have a cue besides colour.
C4: A match that HackCAD guessed MUST stay marked until the member confirms or replaces it.
V1: Each state is recognisable in a greyscale screenshot, and no failure in the recovery scripts opens a modal window.
