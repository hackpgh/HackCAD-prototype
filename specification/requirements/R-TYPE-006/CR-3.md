---
id: R-TYPE-006.CR-3
target: R-TYPE-006
kind: revision
version: pending
date: 2026-12-30
issue: "#424"
summary: "as built (#424): a sketch on a face catches the corners of the body, and seven rough edges of the tutorials"
from: ffbddc718b33
to: c446e23be5c6
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** When a project uses tool sets, a switcher at the left of the Model toolbar shows "Model" and each set, with the current one filled. Choosing a set changes the tools and the library shelves, never the workspace tab. The toolbar offers only tools that can use what is selected, in the order the project type gives; with nothing selected it shows the type's starting tools. A flat face, for example, offers Sketch, Push-pull, Fillet and Hole. A tool in use stays visible until it ends. Tools that do not fit go into a "More ▾" menu. Every tool declares once what it can work on, and the toolbar, menus, command search and hints all use that declaration. A tool of Model that is started elsewhere, such as by opening a step in the History bar on the CAM tab, brings the Model workspace first, because a click there is for something else: a placed part, the zero of a job or a part on the plate. Measure works where it is, Job setup goes to CAM, and Print plans is a dialog.
+**Requirement.** When a project uses tool sets, a switcher at the left of the Model toolbar shows "Model" and each set, with the current one filled. Choosing a set changes the tools and the library shelves, never the workspace tab. The toolbar offers only tools that can use what is selected, in the order the project type gives; with nothing selected it shows the type's starting tools. A flat face, for example, offers Sketch, Push-pull, Fillet and Hole. A step stays selected after it was made, and a selected body or step offers the tools that then ask for a face, an edge or a region of it, such as Extrude, Hole, Fillet and Chamfer. A tool in use stays visible until it ends. Tools that do not fit go into a "More ▾" menu. Every tool declares once what it can work on, and the toolbar, menus, command search and hints all use that declaration. A tool of Model that is started elsewhere, such as by opening a step in the History bar on the CAM tab, brings the Model workspace first, because a click there is for something else: a placed part, the zero of a job or a part on the plate. Measure works where it is, Job setup goes to CAM, and Print plans is a dialog.
 
```
