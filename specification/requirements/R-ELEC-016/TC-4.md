---
id: TC-4
title: Narrow gaps on the board
verifies: [C7]
---

GoogleTest.
Given a board with its milling job and a bit that needs 0.40 mm, when two traces are drawn with a 0.28 mm gap at a known position, then the board lists one gap mark there with 0.28 and 0.40.
When the trace is taken away, then the list is empty.
