---
id: TC-1
title: Push aside, and stay away from locked traces
verifies: [C1, C2, C3, C6]
---

GoogleTest.
Given a one-layer board at 0.6 / 0.4 mm with two unlocked parallel traces whose centres are 1.2 mm apart and a net that must pass between them, when it is assisted, then it is routed, each trace has moved, the design check has 0 errors, and a second run on the original board gives an identical result.
Given the same board with one of the traces locked, then the locked trace has not moved and only the other one has.
