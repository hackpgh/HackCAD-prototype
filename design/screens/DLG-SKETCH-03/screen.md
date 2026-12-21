---
id: DLG-SKETCH-03
title: Conflict card
status: active
version: 0.16.7
rev: 6
area: SKETCH
serves: [F-SKT-5]
satisfies: [F-SKT-5.AC1, F-SKT-5.AC2]
over: SCR-SKETCH-01
source: [SRC-15#p40, SRC-18#p7]
maturity: draft
hash: 39553f36bbe7
pins: [definition@0.11.1]
---

E1: Title | "These rules disagree" with a warning triangle | fixed
E2: Explanation | the rules and values in words: "Width is 50, but the two halves are 30 + 30 = 60" | hovering a named rule highlights it in the canvas
E3: Keep new button | "Keep 50 · removes: right half is 30" | names every rule it would remove; for a rule without a size "Keep the new rule · removes: ‹rules›"
E4: Keep old button | "Keep 60" | discards the new rule; has the focus when the card opens, so that Enter changes nothing; "Keep the drawing as it is" for a rule without a size
E5: Make it a reference button | "Show (60), don't enforce it" | shown when the new rule is a dimension
E6: Another rule button | "Remove another rule instead" with a menu arrow | opens a menu of the other ways to make room; shown when there are any; where the card has no room for the sentence it goes on in a second line, as E3 to E5 do
E7: Search note | "Looking for other ways…" in small grey letters, where E6 comes | stands there while the ways after the first are looked for; when they are all found, E6 takes its place, or it says "No other rule can go instead" when there are none; it takes no focus
S1: state open: a clash exists → the items are red and the geometry has not moved
S2: state several ways out: more than one old rule could go → Keep new proposes the most recent rule whose removal settles it, and the menu of E6 has the others, the most recent first; pointing at one previews it
S3: state looking for other ways: the card opens with its first way out as soon as that is found, and E7 says that the others are looked for beside the window, which does not wait; the geometry does not move meanwhile, a choice or Esc ends the search, and the ways that come are added without moving the focus; in a large sketch a few clashes take longer than half a second before even the first way is found
I1: hovering a button previews its result in the canvas
I2: Esc is the same as Keep old; a click in the canvas and Delete do nothing while the card is open, and turning, moving and zooming the view still work
I3: undo after a choice restores the sketch and does not reopen the card
A1: focus moves to the card when it opens, and the explanation is read out; focus returns to the canvas afterwards
