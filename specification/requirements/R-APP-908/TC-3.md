---
id: TC-3
title: A smoke failure warns only
verifies: [C4]
---

**Given** a trial branch whose core calls a function that Emscripten does not have.
**When** it is pushed.
**Then** the `wasm` job is marked failed on the run, and the workflow as a whole is green.
