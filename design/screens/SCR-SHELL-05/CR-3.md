---
id: SCR-SHELL-05.CR-3
target: SCR-SHELL-05
kind: correction
version: 0.6.3
date: 2026-12-15
issue: "#156"
summary: "as built (#156): headers of all groups stay on the bar and shrunk names get shorter before a tool goes into More, Option (Alt) + Enter; TC-1 checks every Electronics tool after the Option-click, since eight headers leave no room for it before; tool names on a Mac were 10 pt, not 13 pt"
pins: [definition@0.4.0]
from: ab77a3153fbe
to: 0edf75b2d0cc
---

## Clauses

@ E7 edit
~ Group header, such as "▾ Electronics" | a group of the toolbar while "Show all tools" is on (SCR-SHELL-02.I4) | before the group's first tool, where the grey group title was; "▾ ‹group›" while the group is open, "▸ ‹group› · ‹n›" with the number of its tools while it is shrunk; the same text size as the tool [-names-]{+names; the tooltip has the whole name, the number and what a click does+}
@ S4 edit
~ state too many tools for the width: → the tools of open groups that do not fit move into a "More ▾" menu at the right, last group first, in a submenu per group; [-headers-]{+the names+} of shrunk groups {+get shorter first, with "…" +}and [-an-]{+the number kept; no header and no+} active tool [-never-]{+ever+} [-move-]{+moves+} into it
@ I7 edit
~ Option (Alt) + click on E7 opens that group and shrinks every other; doing it again on the same header opens them [-all-]{+all; Option (Alt) + Enter does the same+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,4 @@
 
-**Readable tool names (SRC-34).** The tool names are the standard 13 pt control text on a Mac, but most of them showed in the pale grey of disabled buttons when nothing was selected, which is hard to read on a laptop. A4 holds them to the sizes and the contrast of UXR-SHELL-004.
+The headers of open groups also stay on the bar when none of their tools fits, because that is where such a group is shrunk. The app has eight groups, more than the mockup shows, so their headers fill most of a 1280 px window; the names of shrunk groups give way before the tools of an open one do.
+
+**Readable tool names (SRC-34).** The tool names were too small and too pale: macOS gives tool buttons a font of 10 pt, not the standard 13 pt of other controls, and most names showed in the pale grey of disabled buttons when nothing was selected, which is hard to read on a laptop. A4 holds them to the sizes and the contrast of UXR-SHELL-004.
```
