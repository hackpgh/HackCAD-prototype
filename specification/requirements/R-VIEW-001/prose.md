**Requirement.** The 3D view is drawn by one WebGPU renderer (Dawn) inside the Qt window, using Metal, Direct3D 12 or Vulkan depending on the system. It draws shaded triangles and edge lines from the meshes the core supplies and never touches exact geometry. A changed body appears within 0.1 seconds of the core reporting it. Window size and screen scale are followed, so everything stays sharp. If the graphics device is lost, for example after a driver update or sleep, it is created again and nothing is lost. If the computer has no suitable graphics device, a message says so, and the project can still be saved. The same scene can also be drawn into an image, which tests, step pictures and thumbnails use.

On Linux the renderer draws into X11 windows. Under Wayland, where drawing into Qt's window is not built yet, the view shows the off-screen image instead: the same picture, with the extra work of copying it.

**Rationale.** One renderer for every system and later shell (SRC-15#p44).

**Verification.** Image checks on the three systems in CI.
