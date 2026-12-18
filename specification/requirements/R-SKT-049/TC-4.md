---
id: TC-4
title: The conflict card stays for typed values
verifies: [C7]
---

Framework: Qt Test.

**Given** a triangle with sides 30 and 40 sized, and the third side free.

**When** the third side is dimensioned with the tool (it is not determined, so the ghost is a normal one), and 80 is typed and Enter pressed.

**Then** the click places a driving dimension with its present value and opens the value field, without the conflict card; on Enter with 80, which the shape cannot take, the conflict card opens as R-SKT-023 says, naming the three sizes.
