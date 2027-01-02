---
id: SCR-ELEC-03.CR-3
target: SCR-ELEC-03
kind: revision
version: pending
date: 2027-01-02
issue: 133
summary: "As built (#133): symbols can be dragged and turned, Symbols chooses ANSI or IEC, Tidy layout puts all in order after a question, and more than 500 parts stand in rows"
pins: [definition@0.12.4]
from: 7cb08b433b18
to: e1a5f99bcc1b
---

## Clauses

@ E2 edit
~ Symbols | one per part in the netlist | ANSI {+or IEC +}symbols,{+ as E4 has it,+} with designator and value and the names of the pins that need one; [-IEC-]{+a+} [-symbols-]{+controller+} [-when-]{+is+} [-the-]{+a+} [-project-]{+box+} [-asks-]{+with+} [-for-]{+its+} [-it-]{+pins+} [-are-]{+in+} [-not-]{+groups:+} [-built-]{+power,+} [-yet-]{+ground,+} [-(#133)-]{+analog, digital and bus+}
@ E4 edit
~ Symbol style | "ANSI", "IEC" | {+a list after the word "Symbols" +}in the [-view's-]{+strip+} [-menu;-]{+of the view;+} kept with the [-project.-]{+project,+} [-Not-]{+and+} [-built-]{+a+} [-yet-]{+new+} [-(#133)-]{+project starts with ANSI+}
@ E5 edit
~ Tidy layout | — |{+ a button in the strip of the view;+} lays out every symbol again after "This moves symbols you placed." is [-confirmed.-]{+confirmed+} [-Not-]{+with+} [-built-]{+"Tidy+} [-yet-]{+layout";+} [-(#133)-]{+"Keep them" leaves all as it is; one undo brings the old places back+}
@ S5 insert after S4
+ state too many to tidy: the circuit has more than 500 parts → the symbols stand in rows, in the order of their names, and cannot be moved; a sentence says so when it is tried
@ I2 replace
- drag a symbol to tidy the drawing; its lines follow; undo works. Not built yet (#133); dragging moves the paper, and the wheel zooms
+ drag a symbol to tidy the drawing; it moves in steps of 2.54 mm, dashed lines show how its pins stay joined, and its lines are drawn anew where it is dropped. The arrow keys move the selected symbol by one step, with Shift by five, and R turns it. Where there is no room it goes back, and the message names what needs the room. Esc lets go, undo works, and the circuit is never changed; dragging beside a symbol moves the paper, and the wheel zooms

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -5,3 +5,3 @@
 
-AppWindow(type: "Electronics", units: "mm · 0.01 · 0.1 in hole grid", selected: "R1 selected", hint: "Click a part or a line to light it up in every view. Drag the paper to move it, turn the wheel to zoom") tools: {
+AppWindow(type: "Electronics", units: "mm · 0.01 · 0.1 in hole grid", selected: "R1 selected", hint: "Drag the part or press an arrow key to move it, press R to turn it. Its lines follow, and the circuit stays the same") tools: {
   ToolSets()
@@ -33,3 +33,3 @@
       PushButton("Back to 3D")
-      Label("Symbol style:"); ComboBox(items: ["ANSI", "IEC"], currentText: "ANSI").frame(width: 80).id("E4"); Callout(4)
+      Label("Symbols"); ComboBox(items: ["ANSI", "IEC"], currentText: "ANSI").frame(width: 80).id("E4"); Callout(4)
       ToolButton("Tidy layout").border(.separator).id("E5"); Callout(5)
--- a/prose.md
+++ b/prose.md
@@ -1,3 +1,5 @@
-The schematic shows the circuit with standard symbols, for checking against a datasheet or showing to someone. It is drawn from the netlist each time the circuit changes and is read-only in version 1. Moving symbols to tidy it comes with the better layout.
+The schematic shows the circuit with standard symbols, for checking against a datasheet or showing to someone. It is drawn from the netlist each time the circuit changes and is read-only in version 1 as far as connections go. Its symbols can be moved and turned, and they stay where they were put when the circuit changes.
 
-The picture above shows Symbol style and Tidy layout, which are not built yet. A supply and a ground are never drawn as long lines: every pin on them has its own mark with the name of the net, so that no line has to cross the page for them.
+As long as nothing was moved, the drawing is laid out anew with each change of the circuit: what feeds the controller stands on its left, what it drives on its right, supplies point up and grounds point down. Once a symbol was moved, all symbols keep their places, and a part that is added later gets a free place.
+
+A supply and a ground are never drawn as long lines: every pin on them has its own mark with the name of the net, so that no line has to cross the page for them.
```
