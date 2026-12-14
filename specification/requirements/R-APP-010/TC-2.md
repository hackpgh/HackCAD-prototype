---
id: TC-2
title: Not a single value, or not readable
verifies: [C3, C4, C6]
---

GoogleTest, core.

**Given** a field holding 10 mm in a document in inches.
**When** it is given `1 - 3/8`, `12 furlongs`, `1.234,5`, `3/0` and an empty text.
**Then** the first is reported as an expression and not as 1 3/8; the others are refused with reasons quoting `furlongs`, `1.234,5`, `3/0` and "nothing typed"; the field still holds 10 mm.
