---
id: TC-4
title: Up before across
verifies: [C6, C7, C8, C9]
---

**Runner.** GoogleTest (core)

**Given** a job with clamps 25 mm above the stock and three pockets.

**When** the file is read by the interpreter.

**Then** the first move is in Z alone to 35 mm, every rapid in X or Y is at 35 mm or higher, and no rapid ends less than 2 mm above the stock.
