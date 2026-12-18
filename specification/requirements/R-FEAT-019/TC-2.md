---
id: TC-2
title: Not linked any more
verifies: [C5]
---

GoogleTest.

**Given** the mirrored plate of TC-1.

**When** Keep linked is switched off and the original becomes 2 mm thicker; undo is called twice.

**Then** the copy keeps its thickness; after the undo it is linked again.

Test: `mirror_test` `unlinked_keeps_its_shape`: switching Keep linked off is a step of its own in the undo history, so two undos take back the change of thickness and the unlinking.
