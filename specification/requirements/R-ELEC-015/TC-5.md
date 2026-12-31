---
id: TC-5
title: The same drawing, also of a large circuit
verifies: [C11, C12, C13]
---

GoogleTest.
Given a fixed random circuit of 40 parts, when it is drawn twice, then both drawings are equal, and their check sum is the one stored in the test, which every platform has to reach.
Given 200 and 3000 parts, then each is drawn and its time is printed, and a drawing that is no longer wanted stops early and is empty.
Given more than 100,000 pins, then a sentence is returned and no drawing.
