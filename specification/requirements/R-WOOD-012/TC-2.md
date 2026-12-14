---
id: TC-2
title: Own order and a blocked part
verifies: [C3, C4]
---

GoogleTest.

**Given** a drawer bottom held in grooves on all four sides of its box,
**when** the order places the four sides first and the bottom last, and the project is saved and reopened,
**then** the order is kept and a warning names the sides that block the bottom; with the bottom before the last side there is no warning.
