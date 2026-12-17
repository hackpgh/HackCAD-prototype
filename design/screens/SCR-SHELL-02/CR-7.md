---
id: SCR-SHELL-02.CR-7
target: SCR-SHELL-02
kind: correction
version: 0.8.13
date: 2026-12-17
issue: "#189"
summary: "as built (#189): a top row too narrow for tabs, type chip and search turns the search field into a magnifier icon and then shortens tab names (SCR-SHELL-02.S11); TC-5 checks the row fits 1280 px at 200 % with wide letters (R-APP-026.C2)"
pins: [definition@0.4.5]
from: 4ce048988bcc
to: 3ff1d32f6c0d
---

## Clauses

@ S11 insert after S10
+ state narrow top row: the tabs, the type chip and the search field do not fit side by side (wide letters at a large interface scale) → the search field becomes a magnifier icon after the type chip, which opens SCR-SHELL-03 as the field does and names the search and its shortcut in its tooltip; if the row is still too narrow, the tab names are shortened with "…" and each shortened tab shows its whole name and shortcut in its tooltip; every tab, the chip and the icon stay visible, clickable and in the focus order

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -4,2 +4,4 @@
 
+The top row fits that window at 200 % with letters up to twice their usual width. While there is room it is laid out as always; when there is not, the search field gives way first and becomes a magnifier icon, and only then are tab names shortened (S11). The view's own controls never grow for this.
+
 F6 for moving between regions is an assumption; the sources fix only the focus order.
```
