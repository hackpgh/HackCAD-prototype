---
id: DLG-SKETCH-03
title: Conflict card
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-5]
satisfies: [F-SKT-5.AC1, F-SKT-5.AC2]
over: SCR-SKETCH-01
source: [SRC-15#p40, SRC-18#p7]
maturity: draft
hash: 9027cb249d25
pins: [definition@0.2.0]
---

E1: Title | "These rules disagree" with a warning triangle | fixed
E2: Explanation | the rules and values in words: "Width is 50, but the two halves are 30 + 30 = 60" | hovering a named rule highlights it in the canvas
E3: Keep new button | "Keep 50 · removes: right half is 30" | names every rule it would remove
E4: Keep old button | "Keep 60" | discards the new rule
E5: Make it a reference button | "Show (60), don't enforce it" | shown when the new rule is a dimension
S1: state open: a clash exists → the items are red and the geometry has not moved
S2: state several ways out: more than one old rule could go → Keep new offers a menu of the single rules whose removal settles it, the most recent first
I1: hovering a button previews its result in the canvas
I2: Esc is the same as Keep old
I3: undo after a choice restores the sketch and does not reopen the card
A1: focus moves to the card when it opens, and the explanation is read out; focus returns to the canvas afterwards
<!-- file: prose.md -->
The card is a small panel beside the red items, not a window in the middle of the screen. The member can still turn, zoom and read the sketch before choosing.
