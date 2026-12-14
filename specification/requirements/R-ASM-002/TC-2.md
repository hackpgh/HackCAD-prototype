---
id: TC-2
title: Loops
verifies: [C4, C5]
---

**Runner.** GoogleTest (core)

**Given** A contains B, and B contains C.

**When** A is dragged into C.

**Then** it is refused with "A > B > C > A", and nothing changes; a chain of 8 assemblies without a loop works.
