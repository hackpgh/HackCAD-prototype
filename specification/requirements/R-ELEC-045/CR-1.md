---
id: R-ELEC-045.CR-1
target: R-ELEC-045
kind: correction
version: pending
date: 2027-01-02
issue: 133
summary: "As built (#133): flexible wires where no flat one finds a way, the finished layout checked against the netlist, several full breadboards in one layout, a wire over the middle of the rails of a full board, and all the reasons why a part is not shown"
from: e3c3cd5b0bb8
to: 5734ef98bf34
---

## Clauses

@ C1 edit
~ A-ELEC-2 MUST create from the netlist a breadboard layout in which every part sits in an allowed position of R-ELEC-004 and every connection is made by joined [-holes or-]{+holes,+} flat [-wires.-]{+wires or, where no flat wire finds a way, flexible wires, and check the finished layout against the netlist before keeping it.+}
@ C2 edit
~ A-ELEC-2 MUST use a half breadboard when the parts{+ and their wires+} fit and a full one otherwise, and up to four full ones [-side-]{+in+} [-by-]{+one+} [-side,-]{+layout, drawn one below the other and+} joined by flexible wires.
@ C3 edit
~ A-ELEC-2 MUST place two-row parts across the channel and give the main supply [-and ground nets-]{+net+} the top [-rails.-]{++ rail and the main ground net the top − rail of the first board.+}
@ C4 replace
- A-ELEC-2 MUST list parts that have no through-hole legs as not shown, with the reason, and place the rest.
+ A-ELEC-2 MUST list as not shown, each with the reason, the parts that have no through-hole legs, whose legs do not match the holes, that are so wide or whose rows are so close that they cannot be wired, or that find no room on four full breadboards, and place the rest.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -9 +9,2 @@
 Given a circuit with two Nanos and 12 resistors, then a full breadboard or more is used with 0 unmade connections.
+Given circuits at random, when each is shown as a breadboard, then a walk over holes, rails, legs and wires that shares no code with HackCAD finds the nets of the netlist and no others, also when the rails of full boards are parted after hole 25.
--- a/TC-2.md
+++ b/TC-2.md
@@ -8 +8,2 @@
 Given a circuit with one surface-mounted chip, then the chip is listed as not shown and the other parts are placed.
+Given more parts than four full breadboards hold, then each part without room is listed with that reason.
--- a/prose.md
+++ b/prose.md
@@ -1,7 +1,9 @@
-**Requirement.** Any board can be shown as a breadboard. HackCAD places the circuit's parts on a half breadboard (or a full one, or several, if they do not fit) and adds wires until every connection is made. Chips and controller boards sit across the channel, and the main supply and ground use the top rails. All positions follow the normal rules for placing parts.
+**Requirement.** Any board can be shown as a breadboard. HackCAD places the circuit's parts on a half breadboard (or a full one, or two to four full ones in one layout, if they do not fit) and adds wires until every connection is made. Chips and controller boards sit across the channel, and the main supply and ground use the top rails. All positions follow the normal rules for placing parts.
 
-The picture is kept with the project and can be tidied like any breadboard. Making it changes neither the board nor the circuit. Parts that cannot go on a breadboard, such as surface-mounted ones, are listed. If the project already has a breadboard, that one is opened; drawing it again needs a confirmation.
+The breadboard is a layout of its own. It is kept with the project, can be changed like any breadboard, and does not follow later changes of the board it was made from; the app says so in the line under it. Making it changes neither the board nor the circuit. Parts that cannot go on a breadboard are listed under Not shown here, each with the reason: soldered onto a surface, wires in place of legs, legs off the grid of 2.54 mm such as plugs with a pitch of 2 mm, too wide to reach the holes beside them, or no room.
 
-**Rationale.** Members who cannot read a schematic always have a version they recognise (SRC-28#p12). A jumper on the board is only a connection here. The limit of four breadboards is assumed.
+The breadboard is worked out beside the window, which stays usable. Stop or Esc ends it, and then nothing has changed. The same circuit gives the same breadboard on every computer. If the finished layout would join two nets or leave one open, HackCAD says so and keeps nothing, or counts what is open. If the project already has a breadboard, that one is opened; drawing it again needs a confirmation, replaces it in its place and is one step to undo.
 
-**Verification.** Core tests make breadboards for both tutorial circuits and count open connections. A shell test uses it from a project that started with a board.
+**Rationale.** Members who cannot read a schematic always have a version they recognise (SRC-28#p12). A jumper on the board is only a connection here. The limit of four breadboards is assumed. The rails of many full breadboards are parted in the middle. On every rail of a full board that carries a net HackCAD adds a short wire from hole 25 to hole 26 of the rail, which does no harm on a board with rails that run through.
+
+**Verification.** Core tests make breadboards for the night light, a larger circuit and circuits at random, and a walk of their own over holes, rails, legs and wires compares each with its netlist, also with parted rails. A shell test uses it from a project that started with a board.
```
