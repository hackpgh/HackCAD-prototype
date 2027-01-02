---
id: SCR-HELP-02.CR-2
target: SCR-HELP-02
kind: revision
version: pending
date: 2027-01-01
issue: 140
summary: "As built (#140): the line stands in for the list in a small panel, no card while a step is changed, when a field counts as done, and the mockup shows the steps of Joinery"
pins: [definition@0.12.4]
from: 8cc4c4326fc5
to: cb28be1b95ab
---

## Clauses

@ E1 edit
~ Numbered steps of the active tool | the tool's step list | top of the properties panel; done steps have a check mark, the current [-one-]{+one, which is the first that is open,+} is bold
@ E2 edit
~ Progress line, such as "Step [-3-]{+2+} of [-6-]{+3+} · [-Pick-]{+Choose+} the [-shelf"-]{+joint"+} | the same list | a click opens the full card{+ under it, and another closes it; "All steps done · Press Enter to finish" when nothing is open+}
@ S5 insert after S2
+ state small panel: the list would take more than a third of the height of the panel → E2 instead, so that the fields stay in view
@ S6 insert after S5
+ state changing a step: an existing step of the history is opened again → no card
@ I2 replace
- a step ticks when its result exists, not when a button is pressed; undoing it removes the tick
+ a step ticks when its result exists, not when a button is pressed; undoing it removes the tick. What was clicked in the view counts as soon as it is picked; a field counts once the member has set it and holds a value that can be used, so a value that was filled in and left as it was keeps its step open, which holds nothing up
@ A1 edit
~ "Step [-2-]{+1+} done. Step [-3:-]{+2:+} [-pick-]{+Choose+} the [-shelf"-]{+joint"+} is announced when a step ticks

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -5,3 +5,3 @@
 
-AppWindow(type: "Woodworking", saved: "Saved", units: "in · 1/32", selected: "1 part selected", hint: "Click the shelf") tools: {
+AppWindow(type: "Woodworking", saved: "Saved", units: "in · 1/32", selected: "1 part selected", hint: "Choose the joint") tools: {
   ToolButton("Sketch"); ToolButton("Push-pull"); ToolButton("Cut from stock"); ToolButton("Joinery", checked: true); ToolButton("Hole"); ToolButton("Pattern"); ToolButton("Insert part")
@@ -29,5 +29,5 @@
   VBoxLayout(spacing: 10) {
-    HStack(spacing: 8) { Text("Step 3 of 6 · Pick the shelf ▾").id("E2").ref("F-TYPE-4.AC2"); Callout(2); Spacer() }
+    HStack(spacing: 8) { Text("Step 2 of 3 · Choose the joint").id("E2").ref("F-TYPE-4.AC2"); Callout(2); Spacer() }
     HStack(alignment: .top, spacing: 8) {
-      StepCard(title: "Dado joint", done: ["1 Pick the joint", "2 Pick the side panel"], now: "3 Pick the shelf", next: ["4 Set the depth", "5 Set the fit", "6 Apply to all"]).id("E1").ref("F-TYPE-4.AC1")
+      StepCard(title: "Joinery", done: ["1 Click two parts that meet"], now: "2 Choose the joint", next: ["3 Type the sizes"]).id("E1").ref("F-TYPE-4.AC1")
       Callout(1)
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 For tools with more than one step, such as joinery, splitting for the bed and CAM operations. The card observes the member's work; it never blocks them.
+
+**As built (#140).** Each tool of the toolbar that needs more than one thing has a list; tools that are done in one click, and lists that are only read, have none. Drawing tools in a sketch, cuts of a milling job, the tools on a board page and the panels of an assembly are not tools of their own here, so they have no card yet. In a narrow window the properties open only when something is selected, and the card with them.
```
