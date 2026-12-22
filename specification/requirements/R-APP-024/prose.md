**Requirement.** The hardware floor is a typical five-year-old lab PC: 8 GB of memory and integrated graphics with Direct3D 12, Metal or Vulkan. On it, an empty project appears within 3 seconds of starting, and a model of 500,000 triangles turns at 60 frames per second in a full-HD window. Larger models use coarser meshes for parts that look small, distant ones above all, while the view moves, and stay at 30 frames per second or more at 2 million triangles. Full detail returns within half a second after the view stops. The flying toaster project stays below 1.5 GB of memory.

The 30 frames, half second and 1.5 GB are assumed. The sources give the 3 seconds, the 60 frames and the need for coarser meshes beyond 500,000 triangles.

**Rationale.** The lab computers decide whether members use the app at all.

**Verification.** A benchmark that runs in CI for trends, and by hand on the reference lab PC for the limits.
