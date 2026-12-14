---
id: SCR-HELP-03
title: Error coach
status: active
version: 0.1.0
rev: 0
maturity: draft
area: HELP
serves: [F-APP-4]
satisfies: [F-APP-4.AC2, F-APP-4.AC3]
over: SCR-SHELL-02
source: [SRC-16#p5, SRC-16#p6, SRC-16#p11, SRC-16#p14]
hash: 1658d33044fd
pins: [definition@0.2.0]
---

E1: What failed, such as "Fillet too large for this edge" | the failed feature | warning triangle and the feature's name
E2: Why, with the measured cause, such as "The edge is 3 mm long and the radius is 2 mm" | the failure's details | one sentence, no codes
E3: First fix button, such as "Try 1.5 mm" | a value checked to work | applies it at once
E4: Second fix button, such as "Edit fillet" | — | opens the feature's fields
E5: "Suppress" link | — | skips the feature and keeps it in the history
E6: "Details" link | the technical message | for a problem report; closed at first
S1: state no working value found: → E3 is replaced by the closest helpful action, such as "Use a chamfer"
S2: state lost reference: an edge or face no longer exists → "Pick the edge again"; the closest match is highlighted
S3: state several failures: → the first failed feature is shown with "2 more after it"; later ones are often solved by fixing it
S4: state fixed: → the card closes and the timeline returns to normal
I1: entry: a feature fails, or a click on a red feature in the timeline or tree
I2: pointing at E3 previews its result
I3: closing the card leaves the feature red and the rest of the model usable
A1: the card is announced once when it opens; focus stays where the member is working
<!-- file: prose.md -->
Every failure is explained in the same order: what, why, and two ways on. It never takes over the window, because the member may want to carry on and fix it later. It never fades with guided mode.
