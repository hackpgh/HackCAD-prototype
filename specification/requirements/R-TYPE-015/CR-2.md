---
id: R-TYPE-015.CR-2
target: R-TYPE-015
kind: correction
version: 0.14.11
date: 2026-12-18
issue: "#255"
summary: "as built (#255): a group opened by its header shows its tools; the open groups before it shrink too, the nearest first (C8); TC-3"
from: 6c27e916f222
to: c74de1d1f58f
---

## Clauses

@ C8 insert after C7
+ A-UI-1 MUST show on the bar the tools of a group opened by its header: while one of them would move into "More ▾", the open groups before it MUST shrink too, the nearest first, and the shrunk groups are stored as for a click (C6).

## Files

```diff
--- /dev/null
+++ b/TC-3.md
@@ -0,0 +1,13 @@
+---
+id: TC-3
+title: An opened group shows its tools
+verifies: [C2, C8]
+---
+
+Qt Test, shell.
+
+**Given** an All crafts project with "Show all tools" on, every group shrunk except All crafts, in windows of 1280, 1600 and 1920 px, with tool pictures off and on.
+**When** the header of each other group is clicked in turn, starting each time from that state.
+**Then** the header reads "▾ ‹group›", the group's first tool is on the bar, every group before it is shrunk wherever one of its tools is still under "More ▾", and the bar keeps its order: no tool on the bar after one in "More ▾".
+
+**Verification.** Qt Test with the shipped tools, also at 200 % and with wide letters.
--- a/prose.md
+++ b/prose.md
@@ -8,2 +8,4 @@
 
+Opening a craft group while "All crafts" is open first showed only its header: the eleven common tools of All crafts come first and took the row, so every tool of the group went into "More ▾" (#255). A group opened by its header now shrinks the open groups before it, the nearest first, until its tools are on the bar (C8).
+
 **Verification.** Qt Test with the shipped tools in a narrow window, in every width with usual and large text.
```
