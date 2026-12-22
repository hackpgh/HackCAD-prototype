---
id: R-APP-024
title: Speed on the hardware floor
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 24
source: [F-APP-5.AC3, F-APP-5.C3, F-VIEW-1.AC4, SRC-15#p57]
constrained_by: [A-UI-1, A-REND-1]
requires: [R-VIEW-001]
hash: fd6ae2b1a382
pins: [specification@0.20.9]
---

C1: A-UI-1 MUST show an empty project within 3 s of being started from a warm disk on the hardware floor.
C2: A-REND-1 MUST draw a model of 500,000 triangles at 60 frames per second, 1920 × 1080, while orbiting on the hardware floor.
C3: A-REND-1 MUST use coarser meshes for parts far from the camera when a model exceeds 500,000 triangles, and keep at least 30 frames per second at 2,000,000.
C4: A-REND-1 MUST return to full detail within 500 ms of the camera stopping.
C5: A-UI-1 MUST stay below 1.5 GB of memory with the flying toaster project (S8) open.
V1: The measurements are recorded for each release; a step of more than 10 % for the worse fails the build.
<!-- file: TC-1.md -->
---
id: TC-1
title: Trend in CI
verifies: [C1, C2, C3, C5]
---

Benchmark program in CI on fixed runners.

**Given** stored results of the last accepted build.
**When** start-up, orbiting 500,000 and 2,000,000 triangles, and opening the S8 project are each measured five times.
**Then** each median is at most 10 % worse than the stored one, or the build fails.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: Limits on the lab PC
verifies: [C1, C2, C3, C4, C5]
---

Manual, on the HackPGH reference PC (8 GB, integrated graphics), before each release.

**Given** the release build and the benchmark models.
**When** the benchmark is run with its on-screen counter.
**Then** start-up is at most 3.0 s as a median of five; 500,000 triangles run at 60 fps and 2,000,000 at 30 fps or more for a 10 s orbit; full detail is back within 500 ms; and memory with S8 open is below 1.5 GB.
<!-- file: prose.md -->
**Requirement.** The hardware floor is a typical five-year-old lab PC: 8 GB of memory and integrated graphics with Direct3D 12, Metal or Vulkan. On it, an empty project appears within 3 seconds of starting, and a model of 500,000 triangles turns at 60 frames per second in a full-HD window. Larger models use coarser meshes for distant parts and stay at 30 frames per second or more at 2 million triangles. Full detail returns within half a second after the view stops. The flying toaster project stays below 1.5 GB of memory.

The 30 frames, half second and 1.5 GB are assumed. The sources give the 3 seconds, the 60 frames and the need for coarser meshes beyond 500,000 triangles.

**Rationale.** The lab computers decide whether members use the app at all.

**Verification.** A benchmark that runs in CI for trends, and by hand on the reference lab PC for the limits.
