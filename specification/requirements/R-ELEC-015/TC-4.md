---
id: TC-4
title: No circuit can be misread
verifies: [C3, C4, C8, C9, C10]
---

GoogleTest.
Given 300 random circuits of library parts and parts without a symbol, when each is drawn, then reading its lines, dots and names back gives every net with exactly its pins.
And no two nets share a stretch of line, a bend, an end or a dot, and a dot stands exactly where three or more ends of one net meet.
And no symbol or name overlaps another symbol, name or line.
