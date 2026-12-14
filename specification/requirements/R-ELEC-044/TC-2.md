---
id: TC-2
title: While dragging (S9 step 9)
verifies: [C2, C3]
---

Qt Test.
Given the same board, when S1 is dragged next to the sensor and held, then the overlap is hatched before the mouse is released, and the chip beside it reads "Move S1 back"; "more ▾" lists "Re-route these two" and "Make a jumper", and the card lists the same three.
When Move S1 back is clicked, then hatch and chip are gone.
