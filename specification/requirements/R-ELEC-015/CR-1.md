---
id: R-ELEC-015.CR-1
target: R-ELEC-015
kind: correction
version: pending
date: 2026-12-30
issue: "#128"
summary: "Three views and the first schematic as built: the layout used last is remembered until the project is closed, one board is edited at a time, and the schematic cannot be misread: every pin once, no two nets on one line, no name over another, the same drawing on every platform (#128)"
from: 918f2668a711
to: 17ec1034adcf
---

## Clauses

@ C8 insert after C7
+ A-ELEC-1 MUST draw every pin that belongs to a net exactly once, and join it in the drawing to the pins of its own net and to no other.
@ C9 insert after C8
+ A-ELEC-1 MUST NOT let two nets share a stretch of line, a bend, an end or a dot; they may only cross straight over each other.
@ C10 insert after C9
+ A-ELEC-1 MUST place the names of parts, pins and nets so that they overlap neither each other nor a symbol or a line.
@ C11 insert after C10
+ A-ELEC-1 MUST draw the same circuit the same way on every platform.
@ C12 insert after C11
+ A-ELEC-1 MUST NOT draw a circuit of more than 100,000 pins, and says so instead.
@ C13 insert after C12
+ A-UI-1 MUST read the schematic without blocking the window.

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -7,2 +7,2 @@
 Qt Test.
-Given the Schematic view, then Wire, Route, Make jumper and Remove connection are disabled; when Delete is pressed on a selected net, then the netlist is unchanged and the hint bar shows the read-only sentence.
+Given the Schematic view, then the tool Wire or Route is disabled and no menu has Remove connection; when Delete is pressed on a selected net, then the netlist is unchanged and the hint bar shows the read-only sentence.
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,10 @@
+---
+id: TC-4
+title: No circuit can be misread
+verifies: [C3, C4, C8, C9, C10]
+---
+
+GoogleTest.
+Given 300 random circuits of library parts and parts without a symbol, when each is drawn, then reading its lines, dots and names back gives every net with exactly its pins.
+And no two nets share a stretch of line, a bend, an end or a dot, and a dot stands exactly where three or more ends of one net meet.
+And no symbol or name overlaps another symbol, name or line.
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,10 @@
+---
+id: TC-5
+title: The same drawing, also of a large circuit
+verifies: [C11, C12, C13]
+---
+
+GoogleTest.
+Given a fixed random circuit of 40 parts, when it is drawn twice, then both drawings are equal, and their check sum is the one stored in the test, which every platform has to reach.
+Given 200 and 3000 parts, then each is drawn and its time is printed, and a drawing that is no longer wanted stops early and is empty.
+Given more than 100,000 pins, then a sentence is returned and no drawing.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,6 @@
 **Requirement.** Clicking Schematic draws the circuit with standard ANSI symbols, straight from the netlist. Every part has one symbol with its designator and value (R1, 220 Ω). Every net is drawn as lines or as matching labels. A dot marks a real junction of three or more ends; lines that only cross have none. Symbols do not overlap, and lines do not run through them. A part without a symbol is drawn as a box with pin names.
+
+A schematic that can be misread leads to a wrong circuit. So every pin is drawn exactly once, two nets never share a piece of line, a bend, an end or a dot, and a name never lies on another name, a symbol or a line. A net that finds no clear way has its name at each of its pins instead of lines.
+
+The same circuit gives the same drawing on every computer. Large circuits are laid out beside the window, which stays usable; above 100,000 pins a sentence takes the place of the drawing.
 
@@ -8,2 +12,2 @@
 
-**Verification.** A core test reads the drawing back into a netlist and compares. A shell test looks for editing commands.
+**Verification.** Core tests read the drawing back into a netlist and compare, for the night light and for random circuits. A shell test looks for editing commands.
```
