---
id: TC-2
title: A broken profile is named and skipped
verifies: [C4]
---

GoogleTest.

**Given** a folder with the MK4 profile and three copies: one without `nozzle`, one with build X = 0, one with 17 slots,
**when** the folder is loaded,
**then** one profile loads and three errors are returned, each with its file name and `nozzle`, `build_volume.x` and `slots`.
