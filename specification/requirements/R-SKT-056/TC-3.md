---
id: TC-3
title: Nothing moves, rules keep their point
verifies: [C5, C6]
---

Framework: Qt Test.

**Given** a sketch with a rectangle locked in place by Lock position, a dimension of 30 mm from a point to the origin, and a free circle.

**When** the origin is set to the rectangle's corner and then reset.

**Then** every shape, the value of every rule and the attachment are the same before, after and after the reset, the lock keeps its point, the dimension keeps its value, one undo takes back each of the two actions, and a dimension made afterwards from a point to the origin counts from the origin set at that time.
