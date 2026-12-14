---
id: TC-2
title: Whose value
verifies: [C1, C2, C4, C6]
---

Qt Test.

**Given** A356 from the shipped list and a metal "Zamak" without a value,
**when** the panel shows each, and the space then stores 1.25 % for A356,
**then** it reads "A356: 1.3 %" with a source, then "No sourced value · Type your own", then "1.25 % · measured here" with today's date; a data file with a value and no source fails to load.
