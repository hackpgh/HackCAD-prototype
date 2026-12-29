---
id: R-ELEC-003.CR-1
target: R-ELEC-003
kind: correction
version: pending
date: 2026-12-28
issue: "#119"
summary: "as built (#119): the boards are those of BusBoard with rails that run through; the member sets the net of a rail and can delete a proto board; holes are named by row and column"
from: 3614638e6320
to: 4f2492fc830a
---

## Clauses

@ C2 edit
~ A-ELEC-1 MUST join on a breadboard the holes a to e of each column, the holes f to j of each column, and the holes of each power [-rail,-]{+rail over its whole length,+} and nothing else.
@ C7 edit
~ A-ELEC-1 MUST give the top + rail of a new breadboard{+ with rails+} or bus-pattern board the supply net with the most pins and the top − rail the ground net with the most pins when those nets exist, and leave all other rails without a net until the member or a part gives them one.
@ C8 edit
~ A-UI-1 MUST offer the four types with their thumbnails in the Add board dialog, with Columns 24 and Rows 18 as the starting size of the types that can be resized, and keep Add board disabled until [-the-]{+a type is picked and its+} size is valid.
@ C9 insert after C8
+ A-ELEC-1 MUST give a power rail the net the member picks, or none, as one command, and refuse a rail that the board does not have.
@ C10 insert after C9
+ A-ELEC-1 MUST delete a proto board as one command and keep the parts and connections of the circuit.
@ C11 insert after C10
+ A-ELEC-1 MUST name the holes by row and column ("a18"), with row j of a breadboard at the top and column 1 at the left, and the holes of a rail by the sign of the rail and the number of the hole in it ("+3", "bottom-3").

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -3,3 +3,3 @@
 title: Holes and groups per type
-verifies: [C1, C2, C3, C4]
+verifies: [C1, C2, C3, C4, C11]
 ---
@@ -10 +10,2 @@
 And a 24 × 18 perfboard has 432 groups, a 24 × 18 stripboard 18 groups of 24 holes, and a bus-pattern board of 30 columns 64 groups.
+And on the breadboards row j is above row a, column 1 is left of column 2, and the rail holes stand where the data sheet has them.
--- a/TC-3.md
+++ b/TC-3.md
@@ -3,3 +3,3 @@
 title: Several layouts and the rails
-verifies: [C6, C7]
+verifies: [C6, C7, C9, C10]
 ---
@@ -9 +9,3 @@
 Given the same circuit before any layout, when a half breadboard is added, then its top rails carry 5V and GND and its bottom rails carry no net.
+When the bottom + rail is given a net, then it carries it, and with none it carries none; the rails and places are the same after the project is saved and read again; a mini breadboard refuses, because it has no rails.
+When a proto board is deleted, then the netlist is unchanged, and one undo brings the board back.
--- a/TC-4.md
+++ b/TC-4.md
@@ -7,3 +7,3 @@
 Qt Test.
-Given a new Electronics project, when Board, Proto board, Half breadboard and Add board are clicked, then the Breadboard view opens with 30 columns and the tree shows Netlist and Breadboard layout.
+Given a new Electronics project, when Board, Proto board, Half and Add board are clicked, then the Breadboard view opens with 30 columns and the tree shows Netlist and Breadboard layout.
 Given the dialog with Perfboard chosen, then Columns reads 24 and Rows 18; when Columns is set to 101, then Add board is disabled and the field shows "Use 1 to 100 holes."
--- a/prose.md
+++ b/prose.md
@@ -9,3 +9,3 @@
 | Stripboard | the same | one strip per row, along the columns |
-| Bus-pattern board | 1–100 columns | like a breadboard with rails, but soldered |
+| Bus-pattern board | 1–100 columns, ten rows | like a breadboard with rails, but soldered |
 
@@ -13,5 +13,5 @@
 
-A project can hold several layouts of the same circuit. Each has its own placements and wires, and each starts with the circuit's parts listed under Parts to place. On a new breadboard the top + rail takes the main supply net and the top − rail the main ground net, when the circuit has them. Other rails have no net until something gives them one.
+A project can hold several layouts of the same circuit. Each has its own placements and wires, and each starts with the circuit's parts listed under Parts to place. On a new breadboard the top + rail takes the main supply net and the top − rail the main ground net, when the circuit has them. Other rails have no net until a leg with a net is put into them or the member picks one under Power rails in the panel. A board that is added before the circuit has nets starts without them, and they are not filled in later. A proto board can be deleted; the circuit stays.
 
-**Rationale.** The map of joined holes is what makes the shorted-part warning, the hover help and the count of open connections possible. The hole counts are those of common boards and are assumed, as are the size limits and the 24 × 18 start size. Some full-size breadboards have rails that are split in the middle; the library's is not.
+**Rationale.** The map of joined holes is what makes the shorted-part warning, the hover help and the count of open connections possible. The breadboards are those of BusBoard Prototype Systems, from its data sheets BB830 Rev 7, BB400 Rev 7 and BB170 Rev 4.00 (checked 2026-12-28): hole counts, the place of the rail holes and rails that run through from end to end. The BB830 sheet gives no size in millimetres; 165.1 × 52.7 mm is measured from its drawing. Other makers split the rails of a full board in the middle; on such a board the two halves need a wire that HackCAD does not ask for. The bus-pattern board follows the data sheet SB400 Rev 4.00, without its two extra rails and the pads along its centre line. Perfboard and stripboard have the size of their holes, columns × rows × 2.54 mm. The size limits and the 24 × 18 start size are our own.
 
```
