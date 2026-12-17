---
id: DLG-SKETCH-03
title: Conflict card
status: active
version: 0.8.11
rev: 3
area: SKETCH
serves: [F-SKT-5]
satisfies: [F-SKT-5.AC1, F-SKT-5.AC2]
over: SCR-SKETCH-01
source: [SRC-15#p40, SRC-18#p7]
maturity: draft
hash: 6dad0b72f23b
pins: [definition@0.4.5]
---

E1: Title | "These rules disagree" with a warning triangle | fixed
E2: Explanation | the rules and values in words: "Width is 50, but the two halves are 30 + 30 = 60" | hovering a named rule highlights it in the canvas
E3: Keep new button | "Keep 50 · removes: right half is 30" | names every rule it would remove; for a rule without a size "Keep the new rule · removes: ‹rules›"
E4: Keep old button | "Keep 60" | discards the new rule; has the focus when the card opens, so that Enter changes nothing; "Keep the drawing as it is" for a rule without a size
E5: Make it a reference button | "Show (60), don't enforce it" | shown when the new rule is a dimension
E6: Another rule button | "Remove another rule instead" | opens a menu of the other ways to make room; shown when there are any
S1: state open: a clash exists → the items are red and the geometry has not moved
S2: state several ways out: more than one old rule could go → Keep new proposes the most recent rule whose removal settles it, and the menu of E6 has the others, the most recent first; pointing at one previews it
S3: a large sketch: the ways out are looked for before the card opens, and the window waits for the search; for most clashes this is at once, for a few it lasts over half a second, and the geometry does not move meanwhile; the card opening with its first way at once, with the others worked out beside the window, is not built
I1: hovering a button previews its result in the canvas
I2: Esc is the same as Keep old; a click in the canvas and Delete do nothing while the card is open, and turning, moving and zooming the view still work
I3: undo after a choice restores the sketch and does not reopen the card
A1: focus moves to the card when it opens, and the explanation is read out; focus returns to the canvas afterwards
