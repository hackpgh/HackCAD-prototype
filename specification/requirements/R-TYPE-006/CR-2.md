---
id: R-TYPE-006.CR-2
target: R-TYPE-006
kind: revision
version: pending
date: 2026-12-30
issue: "#395"
summary: "as built (#395): a tool of Model started in another workspace goes to Model first"
from: cb9d41cd01d9
to: ffbddc718b33
---

## Clauses

@ meta.design
- [SCR-SHELL-05.E1, SCR-SHELL-05.E2, SCR-SHELL-05.S1, SCR-SHELL-05.S4, SCR-SHELL-05.I2, SCR-SHELL-05.I3]
+ [SCR-SHELL-05.E1, SCR-SHELL-05.E2, SCR-SHELL-05.S1, SCR-SHELL-05.S4, SCR-SHELL-05.I2, SCR-SHELL-05.I3, SCR-SHELL-05.I9]
@ C8 insert after C7
+ A-UI-1 MUST go to the Model workspace before a tool of Model starts in another workspace, also when a step of the history is opened there.
@ C9 insert after C8
+ A-UI-1 MUST NOT go to the Model workspace for Measure, Job setup and Print plans, which are not tools of Model alone.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,11 @@
+---
+id: TC-4
+title: Tools of Model started in another workspace
+verifies: [C8, C9]
+---
+
+Qt Test, shell and viewport.
+
+**Given** a project with a block, and in turn the Assembly, Drawing, CAM and Print workspaces.
+**When** each tool that is built is started there; and on the CAM tab, while the zero of a job is picked, the step Extrude 1 is opened with a double-click in the History bar.
+**Then** the Model workspace shows before the tool starts, and the Job setup panel is closed, so that no click meant for the zero goes to the tool; back on the CAM tab the tool is closed and a click sets the zero; Measure stays in the workspace where it was started.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** When a project uses tool sets, a switcher at the left of the Model toolbar shows "Model" and each set, with the current one filled. Choosing a set changes the tools and the library shelves, never the workspace tab. The toolbar offers only tools that can use what is selected, in the order the project type gives; with nothing selected it shows the type's starting tools. A flat face, for example, offers Sketch, Push-pull, Fillet and Hole. A tool in use stays visible until it ends. Tools that do not fit go into a "More ▾" menu. Every tool declares once what it can work on, and the toolbar, menus, command search and hints all use that declaration.
+**Requirement.** When a project uses tool sets, a switcher at the left of the Model toolbar shows "Model" and each set, with the current one filled. Choosing a set changes the tools and the library shelves, never the workspace tab. The toolbar offers only tools that can use what is selected, in the order the project type gives; with nothing selected it shows the type's starting tools. A flat face, for example, offers Sketch, Push-pull, Fillet and Hole. A tool in use stays visible until it ends. Tools that do not fit go into a "More ▾" menu. Every tool declares once what it can work on, and the toolbar, menus, command search and hints all use that declaration. A tool of Model that is started elsewhere, such as by opening a step in the History bar on the CAM tab, brings the Model workspace first, because a click there is for something else: a placed part, the zero of a job or a part on the plate. Measure works where it is, Job setup goes to CAM, and Print plans is a dialog.
 
```
