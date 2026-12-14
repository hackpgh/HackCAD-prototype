**Context.** The 3D view must be fast on five-year-old lab PCs and later work on iPad and in browsers. Each platform has its own graphics interface: Direct3D 12, Metal or Vulkan (SRC-15#p44, SRC-15#p57).

**Decision.** One renderer is written against WebGPU. On the desktop it runs through Dawn; on the web the browser provides WebGPU.

**Consequences.** There is one renderer to write and test, and step pictures, thumbnails and test captures use the same code off-screen. Dawn is large and slow to build, so a prebuilt package is used; `wgpu-native` offers the same interface if Dawn becomes a burden (SRC-17#p10). Machines without Direct3D 12, Metal or Vulkan are below the hardware floor. CI machines often have no graphics card, so tests there run on a software device, and pictures are compared per operating system only.
