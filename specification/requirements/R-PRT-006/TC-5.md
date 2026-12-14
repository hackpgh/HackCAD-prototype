---
id: TC-5
title: Fast enough and cancellable
verifies: [C7]
---

GoogleTest benchmark.

**Given** a body of 100,000 triangles,
**when** candidates are requested, and requested again at once,
**then** the first request ends as cancelled and the second completes within 2 s on the CI reference machine.
