---
id: TC-2
title: The three cases measure real models
verifies: [C1]
---

**Given** the release build.
**When** `hackcad_bench --json out.json` runs.
**Then** the file has three cases with 20 samples each; the sketch has 200 entities and is fully solved, the preview returns a mesh of the edited extrude, and the rebuilt part has 50 features, all ok.
