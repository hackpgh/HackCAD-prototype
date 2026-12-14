---
id: TC-3
title: Each failure is told apart
verifies: [C4, C5]
---

Against a fake server, simulated clock.

**Given** servers that answer 401, 404, 429 with a reset time of 15:10, and 503; one that never answers; a closed port; one with an untrusted certificate; and an `http://` address.
**When** a report is sent to each.
**Then** the results are: token refused; repository not found; wait until 15:10; server error; no connection, after 15 s; no connection; no connection; and refused before any request. Each server saw at most one issue request.
