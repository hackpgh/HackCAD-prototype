---
id: TC-3
title: Our warnings fail, library warnings do not
verifies: [C3]
---

**Given** a trial branch that adds an unused variable to a core source file, and another that includes a library header known to give a warning.
**When** both are built in CI.
**Then** the first fails on all three systems with `-Wunused-variable`; the second passes.
