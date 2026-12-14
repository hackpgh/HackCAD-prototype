---
id: TC-2
title: One rebuild per pause
verifies: [C3, C4]
---

Qt Test.

**Given** the same sketch, with a rebuild that takes 60 ms.

**When** a corner is dragged for 1 s, held still for 400 ms, dragged for 1 s and released; then 100 is typed for the width.

**Then** three rebuilds are published (pause, release, typed value); the first is requested 150 ms (± 30 ms) after the pause begins; no frame of the sketch takes more than 33 ms.
