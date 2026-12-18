---
id: TC-3
title: The solver tells a determined value without changing the sketch
verifies: [C3, C4]
---

Framework: Catch2.

**Given** the fixtures of the solver tests: the rectangle of TC-2, a triangle with three sides sized, and a 200-entity sketch fully defined but for one free line length.

**When** the solver is asked whether a candidate dimension is determined: the rectangle's bottom length, the triangle's third angle, the free line's length, and the line's length with the free line's end dragged first.

**Then** the answers are yes, yes, no and no; the sketch's constraints and coordinates are bit-identical before and after each question; each answer on the 200-entity sketch takes under 100 ms.
