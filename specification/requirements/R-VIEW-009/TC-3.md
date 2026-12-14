---
id: TC-3
title: Only a look
verifies: [C5, C6]
---

GoogleTest and a benchmark.

**Given** a body in walnut and the 500,000-triangle model in Realistic.
**When** the body is changed to brass, exported as STL and STEP, and Undo is run; and the benchmark runs on the lab PC.
**Then** both files equal those exported before; Undo restores walnut; and the rate is 30 fps or more.
