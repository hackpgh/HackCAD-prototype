---
id: SCR-MODEL-04
title: Editing banner and Used by strip
status: active
version: pending
rev: 5
area: MODEL
maturity: draft
serves: [F-HIST-4, F-HIST-5 (E3 S3 S4 S5 I3)]
satisfies: [F-HIST-4.AC1, F-HIST-4.AC2, F-HIST-4.AC3, F-HIST-5.AC1, F-HIST-5.AC3, F-HIST-5.AC4]
source: [SRC-16#p7, SRC-16#p28, SRC-16#p29, SRC-28#p5, SRC-28#p7, SRC-28#p8]
hash: aaf6aa2b9348
pins: [definition@0.12.4]
refs: [DLG-MODEL-01, SCR-MODEL-02]
---

E1: Amber banner | above the viewport while a step before the end is edited | "Editing step 3 of 9 · Sketch 1".
E2: Back to latest | button in the banner | finishes the edit and returns to the end of the history, wherever the rollback bar stood.
E3: Result / At this step | two-way switch in the banner, only for a sketch that feeds later steps | Result is the default.
E4: Used by strip | under the toolbar while such a sketch is open | chips of the steps built on the sketch, in build order: "Extrude 1 › Fillet 2 › Shell 1".
E5: Chip | one step | its name; a click finishes the sketch, opens the step's panel and opens the sketch again when the panel closes.
E6: Old outline | dashed lines of the edges the part had when the sketch was opened and no longer has | visible until the sketch is finished.
S1: nothing after it: the last step is edited → no banner and no strip.
S2: broken step: its chip is red with a warning triangle and the reason beside it ("wall thicker than the part"); steps after it are grey.
S3: rebuilding: a small spinner on the chips being rebuilt; the last good solid stays visible.
S4: on release: after a rebuild of more than about 1 s → the hint bar says "Large part: it rebuilds when you let go".
S5: At this step: the part as it was before the later steps; E6 is hidden.
S6: more chips than fit: the strip ends in "+3", which opens the full list.
S7: narrow window or wide letters: the banner text, with Result / At this step and Back to latest beside it, ends in an ellipsis where there is no room, and its tooltip has all of it.
I1: entry: double-click a step (SCR-MODEL-02), right-click a face ▸ Edit, or a face in Split view.
I2: exit: Back to latest, or Finish sketch when the sketch was opened from the end; the banner disappears.
I3: dragging in the sketch never waits for the solid.
I4: hover a red chip → the full reason and "Fix", which opens DLG-MODEL-01.
A1: the banner is announced when it appears ("Editing step 3 of 9, Sketch 1"); the switch (E3), where it shows, and then Back to latest are the first stops in the tab order after the toolbar.
