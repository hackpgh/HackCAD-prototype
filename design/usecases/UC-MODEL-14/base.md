---
id: UC-MODEL-14
title: Step through a part's history
status: active
version: 0.15.0
rev: 0
maturity: draft
area: MODEL
persona: all
serves: [F-VIEW-1]
realizes: [F-VIEW-1.UC-4]
satisfies: [F-VIEW-1.AC17, F-VIEW-1.AC18, F-VIEW-1.AC19]
screens: [SCR-MODEL-02, SCR-MODEL-01, SCR-SHELL-06, DLG-SHELL-03]
source: [SRC-42]
hash: aa05dcc6d0b6
pins: [definition@0.10.1, design@0.15.4]
---

G1: Go from one step of a part to another and see, each time, what that step drew or changed, from the angle the member chose.
P1: A part of several steps is open in the Model workspace, and the member has turned and zoomed the 3D view to their liking.
T1: The member clicks a step in the history bar (SCR-MODEL-02.E1), or moves to it with the arrow keys there.
S1: The history rolls back to the step and its shape shows (SCR-MODEL-02.I1).
S2: The view glides, in about a fifth of a second, until what the step drew or changed is in the middle of the 3D view, seen from the same direction (SCR-SHELL-06.I17, SCR-SHELL-06.S8).
S3: The member clicks the next step; its shape shows and the view glides to it in the same way.
X1: S2 — what the step drew or changed is already near the middle and inside the view with room around it → the view does not move.
X2: S2 — it is too large to fit with room around it → the view also moves back, just far enough; it never comes closer by itself.
X3: S2 — the system asks for less motion → the view jumps there at once (SCR-SHELL-06.S3).
X4: T1 — the member picks the step's row in the model tree instead (SCR-MODEL-01.I2), drags the rollback bar after it, or chooses Roll to end → the same glide, to the step, or to the finished part after Roll to end.
X5: S2 — the member starts turning or moving the view during the glide → the glide stops where it is and the member's move goes on.
X6: S2 — the member turned the automatic move off (DLG-SHELL-03.E7) → the view stays where it is; Shift+F brings the step into view when wanted (SCR-SHELL-06.I18).
X7: S3 — the step is already chosen and the member wants it centred again, or the view was moved since → Shift+F, or View ▸ Bring into view, centres it even when it is near the middle (SCR-SHELL-06.I18).
O1: What the chosen step drew or changed is in the middle of the view, nothing of it is cut off by the edge, and the direction of view is the member's own; nothing is recorded in the project.
<!-- file: prose.md -->
Stepping through a part's history is how a member checks what each step did, and how they find the step to change. The view following the chosen step keeps that a matter of clicks: the member never has to pan or zoom to find the step again, and the angle they chose to look from stays theirs (SRC-42). A sketch counts by its curves, a feature by the faces it made or changed; a step with nothing of its own to show (failed, not built, suppressed) brings the whole part into view.
