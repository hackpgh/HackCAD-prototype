---
id: TC-7
title: Which test, and a later one that fails
verifies: [C9, C10]
---

**Runner.** GoogleTest (core)

**Given** a machine that is Ready, also the one that comes with HackCAD, and two test files saved after each other.

**When** the first number is reported, and then the second with X the wrong way.

**Then** the first is refused and nothing changes; the second flips X and leaves the machine Not ready.
