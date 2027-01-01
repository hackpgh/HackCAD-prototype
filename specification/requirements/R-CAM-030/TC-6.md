---
id: TC-6
title: A machine with wrong values
verifies: [C1, C11, C15]
---

**Runner.** GoogleTest (core)

**Given** simulated machines whose axes go up to 30 times too far, take millimetres for inches, or run backwards, Z included, also both at once.
**When** the test file runs on them, up to the stop at which the heading tells the member to end the test.
**Then** they stay within the least free room of the heading: up to 30 times too far until the first stop, up to 6 times until the second, and up to 1.2 times to the end, forwards and backwards. Where both are wrong they stay in it until the first wait ends. A file that lacks a stop, a wait or a slow move, or that moves between a stop and its resume, is refused. Heading and wizard tell the moves in the order of the file, the paper under the pen at the third stop, and the measuring after the end.
