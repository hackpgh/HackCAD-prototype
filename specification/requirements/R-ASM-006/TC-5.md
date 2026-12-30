---
id: TC-5
title: A suggestion is a fixed joint
verifies: [C9]
---

**Runner.** GoogleTest (core), tests/core/library/offers_test.cpp.

**Given** a NEMA 17 and a bracket with a bore.

**When** a suggestion is accepted.

**Then** the joint made is of type fixed and is not marked as added automatically.
