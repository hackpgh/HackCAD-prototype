---
id: R-ELEC-033.CR-1
target: R-ELEC-033
kind: correction
version: pending
date: 2026-12-30
issue: "#120"
summary: "As built: the wiring list and the pin map as views of the circuit, where the lengths and the abilities come from, lists of pins that fit in place of a click on the board, the limits of a pasted list, and what the circuit keeps of a loose wire and a name in code (#120)"
from: 900cd5c4fa2e
to: 35ce75f2c88f
---

## Clauses

@ C1 edit
~ A-ELEC-1 MUST read a pasted list with one connection per line, two pins written as part and pin ("U1 D9", "U1.D9") separated by a tab, comma, "->", "→" or " to ", with an optional net name after a colon, and skip empty lines and lines that start with [-#.-]{+#; a text over 64 KB or 1000 lines, or a line over 500 letters, is refused.+}
@ C6 edit
~ A-ELEC-1 MUST make each name from the part and its signal in capital letters, digits and underscores, starting with a letter, {+that is no word with a meaning in an Arduino program, +}and let the member change [-it.-]{+it; what is typed is turned into such a name.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -8,3 +8,3 @@
 
-Each line names two pins and may end with a net name. Tabs, commas, "->", "→" and "to" all work between the pins, and capital letters do not matter. Before anything is added, HackCAD shows which lines work and why the others do not: "Line 3: no part called ESP23. Did you mean ESP32?" The good lines are then added together as one undo step.
+Each line names two pins and may end with a net name. Tabs, commas, "->", "→" and "to" all work between the pins, and capital letters do not matter. Before anything is added, HackCAD shows which lines work and why the others do not: "Line 3: no part called ESP23. Did you mean ESP32?" The good lines are then added together as one undo step. The text may come from anywhere, so it is limited to 64 KB, 1000 lines and 500 letters in a line.
 
```
