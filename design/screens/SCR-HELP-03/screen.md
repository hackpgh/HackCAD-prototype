---
id: SCR-HELP-03
title: Error coach
status: active
version: 0.16.10
rev: 2
maturity: draft
area: HELP
serves: [F-APP-4]
satisfies: [F-APP-4.AC2, F-APP-4.AC3]
over: SCR-SHELL-02
source: [SRC-16#p5, SRC-16#p6, SRC-16#p11, SRC-16#p14]
hash: 6a05c5fce2b2
pins: [definition@0.11.2, design@0.16.15]
refs: [DLG-MODEL-01]
---

E1: What failed, such as "Fillet 1 could not be built" | the failed feature | the title of the card DLG-MODEL-01 (its E1), with the feature's name
E2: Why, with the measured cause, such as "The edge is 3 mm long and the radius is 2 mm" | the failure's details | the cause of DLG-MODEL-01 (its E2): plain sentences, no codes; a failure the coach does not recognise gets a general explanation
E3: First fix button, such as "Try 1.5 mm" | the largest tidy value that builds, tried in the evaluator | the default button of the card; applies it at once as one step that Undo takes back
E4: Second fix button "Edit" | — | the card's Edit (DLG-MODEL-01.E4): opens the feature's fields, for a failed feature too
E5: "Suppress" button | — | the card's Suppress (DLG-MODEL-01.E5): skips the feature and keeps it in the history
E6: "Details" button | the technical message, such as "kernel_failure: BRep_API: command not done" | a toggle under the buttons; the text is hidden until it is pressed
S1: state no working value found: no size builds, or none was found in 0.9 s → E3 is hidden and the cause ends with what else helps, such as using a chamfer
S2: state lost reference: an edge or face no longer exists → the card's missing item (DLG-MODEL-01.E7) with "Pick an edge" or "Pick another"; the closest match is highlighted
S3: state several failures: → the first failed feature is shown with "2 more after it"; later ones are often solved by fixing it
S4: state fixed: → the card closes and the timeline returns to normal
I1: entry: the card DLG-MODEL-01 opens on a failed feature as its I1 says; the coach is read beside the window and fills the card when it arrives
I2: E3's tooltip says the size is the largest that builds and that Undo takes it back (no preview yet)
I3: closing the card leaves the feature red and the rest of the model usable
A1: the card is announced once when it opens and takes the focus, as DLG-MODEL-01.A1 says; Esc gives it back
