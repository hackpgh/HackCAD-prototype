**Requirement.** The same part drawn many times costs little more than once, far or folded parts are drawn in simplified form, and the app says when it is doing so.

- The viewport must draw all instances of the same source and size from one mesh in memory.
- The viewport must keep at least 30 frames a second on the minimum hardware while a 500-part assembly with 2 million triangles is turned, and 60 at 500,000 triangles.
- The assembly solver must respond to dragging one jointed part in that assembly within 33 ms a step.
- The viewport must draw folded sub-assemblies that are not being edited in simplified form, with their outer size kept within 1%, and must return to full detail when they are opened or selected.
- The viewport must use full detail for interference checks, exports and drawings, whatever is on the screen.
- The app window must say in the status block which groups are simplified.

**Rationale.** MX-5 asks for more than 500 parts at interactive speed, and SRC-15#p57 for 60 frames a second at 500,000 triangles. The values for 2 million triangles and for dragging are assumed.

**Verification.** Performance tests in CI with a generated assembly; GoogleTest shows that simplified shapes never reach a check or a file. A 500-part assembly can be turned, selected and dragged without noticeable delay.
