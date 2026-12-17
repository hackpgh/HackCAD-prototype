---
id: TC-5
title: A size that follows from the others
verifies: [C8, C5]
---

Framework: Qt Test; `ViewportDimensionTest::aMeasuredHeightFollows` for the brackets and `theMenuIsOneStepEach` for the menu. The text of the note is not asserted yet; the Qt Test case of the same name checks only that the size is a reference.

**Given** the side of a control pod, 6 in deep, 1 1/2 in high at the front, with a slope of 30°, so that the rear height follows.

**When** the rear height is dimensioned with the Dimension tool and Enter is pressed, and then the depth is changed to 7 in.

**Then** the size is shown as (4.964) in brackets and as a measure, not as a name; after the change it reads (5.541); the hint bar says "The other sizes give 4.964 already, so it only measures"; Make driving on its menu is one undo step.
