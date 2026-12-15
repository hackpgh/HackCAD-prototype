---
id: SCR-SHELL-05.CR-2
target: SCR-SHELL-05
kind: revision
version: 0.5.0
date: 2026-12-14
summary: "SRC-34 (developer prompt 2026-12-14): group headers shrink groups of the Show all tools bar, kept per member (E7, S4, S5, I6, I7, A3); tool text sizes and contrast (A4); mockup"
pins: [definition@0.4.0]
from: bc2d32905a75
to: ab77a3153fbe
---

## Clauses

@ meta.serves
- [F-TYPE-3 (E1 E2 I2 I3), F-TYPE-5 (E3 E4 E5 E6 S2 S3 I4 I5)]
+ [F-TYPE-3 (E1 E2 E7 S4 S5 I2 I3 I6 I7 A3), F-TYPE-5 (E3 E4 E5 E6 S2 S3 I4 I5), F-APP-5 (A4)]
@ meta.satisfies
- [F-TYPE-3.AC2, F-TYPE-3.AC4, F-TYPE-5.AC1, F-TYPE-5.AC2, F-TYPE-5.AC3]
+ [F-TYPE-3.AC2, F-TYPE-3.AC4, F-TYPE-3.AC6, F-TYPE-5.AC1, F-TYPE-5.AC2, F-TYPE-5.AC3, F-APP-5.AC7]
@ meta.source
- [SRC-16#p33, SRC-16#p8, SRC-28#p21, SRC-28#p22, SRC-15#p23, SRC-15#p33]
+ [SRC-16#p33, SRC-16#p8, SRC-28#p21, SRC-28#p22, SRC-15#p23, SRC-15#p33, SRC-34]
@ E7 insert after E6
+ Group header, such as "▾ Electronics" | a group of the toolbar while "Show all tools" is on (SCR-SHELL-02.I4) | before the group's first tool, where the grey group title was; "▾ ‹group›" while the group is open, "▸ ‹group› · ‹n›" with the number of its tools while it is shrunk; the same text size as the tool names
@ S4 edit
~ state too many tools for the width: → the [-last-]{+tools+} [-group-]{+of+} [-moves-]{+open groups that do not fit move+} into a "More ▾" menu at the [-right-]{+right, last group first, in a submenu per group; headers of shrunk groups and an active tool never move into it+}
@ S5 insert after S4
+ state group shrunk: → only its E7 shows, with the count; its tools are neither on the bar nor in "More ▾", except an active tool, which shows right after the header until it ends
@ I6 insert after I5
+ clicking E7 shrinks or opens its group; the choice is saved for the member at once and holds in every project they open, and when "Show all tools" is next turned on
@ I7 insert after I6
+ Option (Alt) + click on E7 opens that group and shrinks every other; doing it again on the same header opens them all
@ A3 insert after A2
+ E7 is a button announced with the group, its state and its number of tools, such as "Electronics tools, shrunk, 8 tools"; Space or Enter toggles it
@ A4 insert after A3
+ tool names on E2, E4 and E7 and the names and descriptions on E3 follow the text sizes of UXR-SHELL-004.C1; the name of a tool that cannot be used with the selection follows UXR-SHELL-004.C7

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -53,2 +53,17 @@
   .frame(maxWidth: .infinity)
+  Separator()
+  Text("Show all tools: Woodworking and Motion shrunk to their headers, Electronics kept open").bold()
+  ToolBar {
+    ToolButton("▾ All crafts").id("E7").ref("F-TYPE-3.AC6"); Callout(7)
+    HStack(spacing: 4) { ToolButton("Sketch"); ToolButton("Extrude"); ToolButton("Fillet"); ToolButton("Hole") }
+    Separator()
+    ToolButton("▸ Woodworking · 6")
+    Separator()
+    ToolButton("▾ Electronics")
+    HStack(spacing: 4) { ToolButton("Board"); ToolButton("Cutout"); ToolButton("Wire"); ToolButton("Jumper"); ToolButton("Connector"); ToolButton("Design check") }
+    Separator()
+    ToolButton("▸ Motion · 5")
+    Spacer()
+  }
+  .frame(maxWidth: .infinity)
   HStack(spacing: 10) {
--- a/prose.md
+++ b/prose.md
@@ -3 +3,5 @@
 The same picture is used here, in command search, on hover cards and in right-click menus. The History timeline follows the same Show pictures setting.
+
+**Shrinking groups (SRC-34).** With tool sets on, the switcher (E1) already shows one set at a time, so the bar only overflows by set when "Show all tools" puts every group side by side. There each group's title becomes a header (E7) that shrinks the group to its name and the number of its tools, so a member keeps the group they work with in full and the rest take a few words each. Shrunk groups are not put into "More ▾": the menu is for open tools that did not fit, and a shrunk group opens with one click on its header. Option + click is the shortcut for "only this group". The choice belongs to the member, not the project, because "Show all tools" itself is the member's (SCR-SHELL-02.I4) and the crafts a person cares about follow them from project to project; a per-project choice would make every new project overflow again.
+
+**Readable tool names (SRC-34).** The tool names are the standard 13 pt control text on a Mac, but most of them showed in the pale grey of disabled buttons when nothing was selected, which is hard to read on a laptop. A4 holds them to the sizes and the contrast of UXR-SHELL-004.
```
