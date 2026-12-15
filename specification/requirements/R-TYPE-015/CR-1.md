---
id: R-TYPE-015.CR-1
target: R-TYPE-015
kind: correction
version: 0.8.9
date: 2026-12-15
issue: "#156"
summary: "as built (#156): headers of all groups stay on the bar and shrunk names get shorter before a tool goes into More, Option (Alt) + Enter; TC-1 checks every Electronics tool after the Option-click, since eight headers leave no room for it before; tool names on a Mac were 10 pt, not 13 pt"
from: aaf6825aeb3f
to: 6c27e916f222
---

## Clauses

@ C1 edit
~ A-UI-1 MUST show, while "Show all tools" is on, a header button before each group of the toolbar in place of its title: "▾ ‹group›" while the group is open, "▸ ‹group› · ‹n›" with the number of its tools while it is shrunk.{+ Where the bar is too narrow for a name, it is shortened with "…", the number stays as long as the width allows, and the tooltip has the whole name.+}
@ C3 edit
~ A-UI-1 MUST open the group and shrink every other one when its header is [-clicked-]{+clicked, or Enter is pressed on it,+} with Option (Alt) held, and open them all when that is done again on the same header.
@ C5 edit
~ A-UI-1 MUST move only tools of open groups into "More ▾", the last group's first, in a submenu per group, and MUST keep the headers of [-shrunk-]{+all+} groups on the bar.{+ The names of shrunk groups MUST get shorter, down to about six letters, before a tool of an open group moves.+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -10,2 +10,2 @@
 **When** the headers are read; "Woodworking", "Motion" and "All crafts" are clicked; then "Electronics" is Option (Alt)-clicked twice; then Motion's header is focused and Space pressed; then a Motion tool is started from command search and Motion is shrunk.
-**Then** each group has an open header "▾ ‹group›"; after the clicks those groups read "▸ ‹group› · ‹n›" with their tool counts, every Electronics tool is on the bar, "More ▾" lists no tool of a shrunk group and, if shown, only open groups' tools in submenus by group; the first Option (Alt)-click leaves only Electronics open and the second opens all; Space toggles Motion; the started Motion tool stays visible after "▸ Motion" until it ends; and each header is announced such as "Motion tools, shrunk, 5 tools".
+**Then** each group has an open header "▾ ‹group›"; after the clicks those groups read "▸ ‹group› · ‹n›" with their tool counts (a long name may be shortened with "…"), "More ▾" lists no tool of a shrunk group and, if shown, only open groups' tools in submenus by group; the first Option (Alt)-click leaves only Electronics open, with every one of its tools on the bar and no "More ▾", and the second opens all; Space toggles Motion; the started Motion tool stays visible after "▸ Motion" until it ends; and each header is announced such as "Motion tools, shrunk, 5 tools".
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** While "Show all tools" shows every tool grouped by craft, each group's title is a header that shrinks the group to its name and its number of tools, or opens it again. Option (Alt) + click keeps only that group open. Shrunk groups take no tools onto the bar or into "More ▾", which only collects open tools that did not fit, so a member keeps the group they work with in full. An active tool of a shrunk group still shows after its header. The shrunk groups belong to the member and hold in every project.
+**Requirement.** While "Show all tools" shows every tool grouped by craft, each group's title is a header that shrinks the group to its name and its number of tools, or opens it again. Option (Alt) + click keeps only that group open. Where room is short, the names of shrunk groups are shortened first, so that the open group gets it. Shrunk groups take no tools onto the bar or into "More ▾", which only collects open tools that did not fit, so a member keeps the group they work with in full. An active tool of a shrunk group still shows after its header. The shrunk groups belong to the member and hold in every project.
 
@@ -6,2 +6,4 @@
 
-**Verification.** Qt Test with the shipped tools in a narrow window.
+**As built.** "Show all tools" shows eight groups, whichever tool sets are on. Their headers alone take about 840 px of a window of 1280 px, so shrinking three groups is not enough to show all of Electronics there, as TC-1 first asked: 3D print comes before it. Option + click on Electronics shows it in full, also with the letters of a Mac, because the names "Woodworking" and "CNC toolpaths" get shorter.
+
+**Verification.** Qt Test with the shipped tools in a narrow window, in every width with usual and large text.
```
