---
id: TC-2
title: One rebuild per pause
verifies: [C3, C4]
---

Qt Test.

**Given** Sketch 2 of the block of TC-1 open, with a pocket that takes 60 ms to build.

**When** a corner is dragged in steps 10 ms apart, held still for 400 ms, dragged again and released; then a value is typed for its width.

**Then** no rebuild is requested while it moves; three rebuilds are published (pause, release, typed value); the first is requested no sooner than 150 ms after the last move; the sketch shows each move before the next one. No frame times are measured.
