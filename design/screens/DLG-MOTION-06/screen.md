---
id: DLG-MOTION-06
title: Lift mechanism
status: active
version: pending
rev: 2
maturity: draft
area: MOTION
kind: Panel
serves: [F-MOT-4]
satisfies: [F-MOT-4.AC1, F-MOT-4.AC2, F-MOT-4.AC3, F-MOT-4.AC4]
hash: c3d7daf4650e
pins: [definition@0.12.4]
---

E1: Weight bar | moving part and spring range | "Weight of Lift panel", a bar with the range in green, amber from half of its lower end, red below and above, the weight as a black marker, and the numbers "10.2 lb · range 14 to 22 lb". Above it the mechanism, how many of it are in use and for how many its range is stated: "Lift-top mechanism, spring assist · 2 in use, range for 2"
E2: What it means | result | In a frame of the result's colour: the result in two or three words, "Lift panel is lighter than the spring range, so it would rise a little on its own.", then "Calculated. What will stand on it isn't counted." and, for a mechanism with made-up figures, "The range is made up, as an example: use the one of your maker."
E3: Suggestion | library | "Use Lift-top mechanism, light-duty (its range includes 10.2 lb)" as a button, or which range to look for when nothing in the library fits; shown while the result is not green
E4: Mounting rules | library part | The rules of the library part, such as "Set back 1 1/2 in from the front edge"
E5: What was counted | lifted parts | Each part with its weight and its material, such as "Lift panel: 10.2 lb, typed density"
E6: Type a weight | member | A lifted part from a list, a field for what the scales say of one of them, and "Set"; 0 takes the weight from the material again
E7: Good to know | result | What the figures rest on and what was left out: an example or not, average densities, references by name, screws, glue and finish, and what will stand on it
S1: state good: every weight that it may have is in range → green frame, check mark and "Good match"
S2: state poor: lighter than the range, but at least half of its lower end → amber frame, exclamation circle and "Too light"
S3: state bad: heavier than the range, or lighter than half of its lower end → red frame, warning triangle and "Too heavy" or "Much too light"
S4: state unknown: a lifted part has no material or no density → no colour, "Weight unknown" and "Set a material for Lift panel."
S5: state not clear: the range is stated for another number of mechanisms than are in use, a part rests on something else too, or the weight is not exact enough → no colour, "Not clear" and the reason
S6: state working out: the parts are being rebuilt or looked at → no colour and no weight, "Working out the weight…"
I1: entry: opens when a part with a spring range is inserted in Assembly and no other panel is in use, from "Lift mechanism…" in its right-click menu in the tree, and by a click on its warning in the Joints list
I2: The suggestion takes the place of every mechanism that lifts the same part, as one step of Undo; where the mounting pattern is another one, the new ones stay where the old ones were, without joints, and the panel says to place and join them again
A1: The result word is always shown beside the bar, and is read out with its sentence when it changes
