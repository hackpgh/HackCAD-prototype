---
id: TC-1
title: A push starts three jobs
verifies: [C1, C2]
---

**Given** a branch with a change to one core file.
**When** it is pushed.
**Then** one workflow run starts with a build job each for `mac-arm64`, `linux-x64` and `win-x64`, beside the jobs of R-APP-905; each log shows the configure, build and test commands with that preset, and the run is green.
