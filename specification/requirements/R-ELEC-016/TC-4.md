---
id: TC-4
title: Narrow gaps on the board
verifies: [C7]
---

GoogleTest.
Given a bit that needs 0.40 mm and a fixture report of a 0.28 mm gap at a known position, then the board lists one gap mark there with 0.28 and 0.40.
When the trace is moved and a new report has no gaps, then the list is empty.
