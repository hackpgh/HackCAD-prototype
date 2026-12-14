**Requirement.** The middle mouse button orbits, with Shift it pans, and the wheel zooms towards the pointer. A setting offers Fusion style instead, where the middle button pans and Shift with it orbits. On a trackpad, two fingers orbit, Shift and two fingers pan, and a pinch zooms. The view turns around what is under the pointer and keeps "up" upright. The keys 1 to 7 go to front, top, right, isometric, back, bottom and left, and so does the view cube. O switches between perspective and orthographic without a jump in size. A jump is animated for at most 0.3 seconds. "Zoom to fit" frames the selection or the whole model. A model that the member has not looked at from elsewhere yet stays framed by itself, so a first body is always in view whatever its size.

Assumed: SketchUp style as the default (the UX design leaves this open, SRC-16#p35); the order of keys 5 to 7; the trackpad gestures; and the 0.3 seconds. Support for a 3D mouse is also an open question and is not included.

**Rationale.** Members arrive from both SketchUp and Fusion, and navigation is the first thing that feels wrong.

**Verification.** Qt Test with simulated input, reading the camera.
