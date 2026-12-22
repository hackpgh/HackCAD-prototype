---
id: R-APP-024.CR-1
target: R-APP-024
kind: correction
version: pending
date: 2026-12-22
issue: "#141"
summary: "as built (#141): lighter meshes while the camera moves, HackCAD --measure-startup and --measure-orbit, and the benchmark names of the floor run"
from: fd6ae2b1a382
to: 8fe09525e5e2
---

## Clauses

@ C3 edit
~ A-REND-1 MUST use coarser meshes for parts [-far-]{+small+} [-from-]{+on the screen while+} the camera{+ moves,+} when a model exceeds 500,000 triangles, and keep at least 30 frames per second at 2,000,000.

## Files

```diff
--- a/TC-M1.md
+++ b/TC-M1.md
@@ -8,4 +8,4 @@
 
-**Given** the release build and the benchmark models.
-**When** the benchmark is run with its on-screen counter.
-**Then** start-up is at most 3.0 s as a median of five; 500,000 triangles run at 60 fps and 2,000,000 at 30 fps or more for a 10 s orbit; full detail is back within 500 ms; and memory with S8 open is below 1.5 GB.
+**Given** the release build, with its built-in scenes of 500,000 and 2,000,000 triangles (R-APP-912 TC-M1), and the S8 project.
+**When** `HackCAD --measure-startup` runs five times, `HackCAD --measure-orbit 500000` and `HackCAD --measure-orbit 2000000` once each, and S8 is opened while the system's monitor shows the app's memory.
+**Then** the median `first_frame` is at most 3000 ms; at 500,000 triangles `within_16_7_ms` is at least 0.95 (60 fps), and at 2,000,000 the median frame is at most 33.3 ms (30 fps); `full_detail_ms` is at most 500 in both; and memory with S8 open is below 1.5 GB.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** The hardware floor is a typical five-year-old lab PC: 8 GB of memory and integrated graphics with Direct3D 12, Metal or Vulkan. On it, an empty project appears within 3 seconds of starting, and a model of 500,000 triangles turns at 60 frames per second in a full-HD window. Larger models use coarser meshes for distant parts and stay at 30 frames per second or more at 2 million triangles. Full detail returns within half a second after the view stops. The flying toaster project stays below 1.5 GB of memory.
+**Requirement.** The hardware floor is a typical five-year-old lab PC: 8 GB of memory and integrated graphics with Direct3D 12, Metal or Vulkan. On it, an empty project appears within 3 seconds of starting, and a model of 500,000 triangles turns at 60 frames per second in a full-HD window. Larger models use coarser meshes for parts that look small, distant ones above all, while the view moves, and stay at 30 frames per second or more at 2 million triangles. Full detail returns within half a second after the view stops. The flying toaster project stays below 1.5 GB of memory.
 
```
