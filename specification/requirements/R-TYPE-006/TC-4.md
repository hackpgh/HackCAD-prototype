---
id: TC-4
title: Tools of Model started in another workspace
verifies: [C8, C9]
---

Qt Test, shell and viewport.

**Given** a project with a block, and in turn the Assembly, Drawing, CAM and Print workspaces.
**When** each tool that is built is started there; and on the CAM tab, while the zero of a job is picked, the step Extrude 1 is opened with a double-click in the History bar.
**Then** the Model workspace shows before the tool starts, and the Job setup panel is closed, so that no click meant for the zero goes to the tool; back on the CAM tab the tool is closed and a click sets the zero; Measure stays in the workspace where it was started.
