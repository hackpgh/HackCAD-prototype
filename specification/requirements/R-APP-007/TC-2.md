---
id: TC-2
title: Autosave does not get in the way
verifies: [C3]
---

GoogleTest, core.

**Given** a document with 2,000 features, and a commands-per-second driver sending a small change every 16 ms.
**When** an autosave starts during the run.
**Then** no command takes more than 5 ms longer than the median of those before the autosave. Because a busy computer holds up programs too, the run is repeated up to 8 times and has to succeed once.
