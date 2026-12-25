---
id: TC-2
title: A direction held by another rule
verifies: [C5, C6]
---

Framework: Qt Test.

**Given** a hexagon whose bottom side is horizontal by a rule, and one without such a rule whose corner lies on a locked point.

**When** the first is selected; its rule is removed; then for the second an angle is typed that would take its corner off the point.

**Then** for the first, Angle is grey, Turn is off and the line reads "Held by: " and the words the rule has in the list, such as "Line 6 is horizontal"; without the rule both are available; the second is refused with the reason under the field, and the sketch is unchanged.
