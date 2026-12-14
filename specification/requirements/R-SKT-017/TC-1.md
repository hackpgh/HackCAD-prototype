---
id: TC-1
title: A sentence for each rule
verifies: [C1, C2, C6]
---

Framework: GoogleTest.

**Given** a sketch with a rectangle, two lines, two circles, an arc and one constraint of each of the thirteen types.

**When** the sentences are produced in English, and again with a test language whose templates wrap every sentence in « ».

**Then** the English list equals the stored golden list, which contains "Top edge is horizontal" and "Circle 1 and Circle 2 have the same centre"; every sentence of the test language is wrapped.
