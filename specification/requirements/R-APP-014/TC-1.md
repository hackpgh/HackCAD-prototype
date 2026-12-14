---
id: TC-1
title: The token leaves no trace
verifies: [C1, C2]
---

Qt Test with a fake credential store.

**Given** an empty application data folder and the token `ghp_CANARY123`.
**When** the token is saved, a report is sent, a send fails with 401, and the app closes; then the fake store is made unavailable and the token is entered again.
**Then** the store held the token; no file in the data, log or temporary folder contains `CANARY`; and the last attempt stores nothing and says "This computer has no safe place for the token, so reports are off".
