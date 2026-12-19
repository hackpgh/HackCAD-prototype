---
id: SRC-40
title: "Developer note: a selected sketch stays selected on a click or a box on empty space (2026-12-18)"
recorded: 2026-12-18
---

> If sketch is selected outside of sketch mode, and user clicks somewhere that is not a part, the sketch should not be deselected and hidden.  This is confusing and will be frequent source of error.

> If a sketch is selected and user drags a box within the sketch, then the sketch is deselected

Context: two notes from testing a woodworking project, filed as issues #257 and #251. The first sets the rule: a sketch selected outside sketch mode leaves the selection only when something else is picked, on Shift+click on it, on Esc or from the model tree and the Sketches tab, not on a click on empty space or on anything that is not a part. The second reports a box drawn within a selected sketch's drawing in the 3D view; it is read as following the same rule.
