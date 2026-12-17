---
id: TC-7
title: The card shows the candidates and changes nothing
verifies: [C12, C13]
---

Qt Test `ViewportRepairTest::aGuessIsAccepted`, `aShapeKeepsItsForm`, `theViewShowsWhereItWas`, `aCandidateIsOutlined` and `theKeysAreEnough`; GoogleTest `resolver.does_not_choose_between_two_that_are_alike`, `repair.a_guess_waits_for_somebody` and `repair.a_projected_edge_is_followed_again`.

**Given** a projected edge whose source has been redrawn so that it is likely, one that has two equally alike parts, and a projected shape that has lost its edge.

**When** the card is opened, a candidate is accepted, another part is picked, and Keep its shape is chosen, each followed by undo.

**Then** the card shows the old place with a cross and the candidates with their per cent while the document is the same as before it was opened; two about equally alike parts are lost and both are shown; each of the three choices is one undo step that restores the state before it exactly; the shape that was kept stays as it is and follows no edge.
