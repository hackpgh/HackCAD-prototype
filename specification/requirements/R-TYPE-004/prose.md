**Requirement.** A project has one window with twelve regions: workspace tabs, project type chip, command search, context toolbar, model tree, library rail, viewport, view cube, properties panel, hint bar, history timeline and status bar. What to do is on top, what exists is on the left, the model is in the middle, what is being changed is on the right, and what happened is along the bottom. The regions are in the same place in every workspace; only their contents change. The smallest window is 1280 × 800. Below 1440 px, times the interface scale, the side panels become icon rails that open over the view. Window size and panel widths are remembered per member, and a window is never left outside the visible screens. Every control has a fixed object name for the test scripts. The window answers a click or key within 0.1 seconds, even while geometry is being built (limit assumed).

In the first stage, regions are placeholders with their name and empty text. Later stages fill them.

**Rationale.** A window that never rearranges itself is the answer to members' complaint about workbench switching in FreeCAD (SRC-15#p2).

**Verification.** Qt Test on positions and sizes.
