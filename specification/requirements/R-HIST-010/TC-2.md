---
id: TC-2
title: Every code has words
verifies: [C1, C6]
---

GoogleTest over the list of codes.

**Given** each error code with sample values, in a millimetre and in an inch project, and one unknown code.

**When** the texts are made.

**Then** each has a step name, a cause of one sentence and no words such as BRep, TopoDS or exception; lengths read "5 mm" and "0.197 in"; the unknown code gives "<step> could not be built." with the general explanation.
