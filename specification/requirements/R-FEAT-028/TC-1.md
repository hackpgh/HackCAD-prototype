---
id: TC-1
title: TOAST and panel labels
verifies: [C1, C3, C5]
---

GoogleTest.

**Given** the toaster's flat front, the text TOAST in a bundled font, 12 mm high; and a 3 mm acrylic panel with the label X−.

**When** the first is raised by 0.6 mm, the second engraved by 0.01 in.

**Then** the bounding box grows by 0.6 mm; O and A have holes; all raised faces have one common role; the label's floor lies 0.254 mm below the face.

Automated: core test `artwork.words_are_raised_with_their_holes_and_share_one_role`; shell test `viewport_artwork_test`, `wordsOnAFace`.
