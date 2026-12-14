Draws the 3D view. It is one renderer written against the WebGPU interface and run through Dawn, which uses Direct3D 12 on Windows, Metal on macOS and Vulkan on Linux; the browser's own WebGPU will serve the web version (SRC-15#p44, SRC-17#p4). It takes a window handle from the shell and meshes from the C interface, so it belongs to neither and can be reused by every shell.

It draws shaded faces and edge lines, ghost previews, sketch overlays, section cuts, see-through parts, materials, toolpaths and the stock during simulation. It answers what is under the pointer by face and edge name. It also draws off-screen: a fixed three-quarter view of each history step for the step pictures (SRC-15#p45), file thumbnails, and captures for tests.

Large models are kept smooth by drawing repeated parts once with many transforms and by switching distant parts to lighter meshes.
