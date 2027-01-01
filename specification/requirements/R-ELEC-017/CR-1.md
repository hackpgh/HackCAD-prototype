---
id: R-ELEC-017.CR-1
target: R-ELEC-017
kind: correction
version: pending
date: 2027-01-01
issue: "#129"
summary: "As built (#129): Promote reads the breadboard into the circuit, names the rails and makes a milled board or a perfboard, a jumper hops over what is in the way, 0.2 in for the night light instead of 0.3 in, belongs to the board and not to the library, and Assist offers it where it finds no way"
from: eb9b51c8200d
to: 60af3e3d8316
---

## Clauses

@ C2 edit
~ A-ELEC-1 MUST read every joined group and wire of the breadboard as connections and add those missing from the netlist before it [-promotes.-]{+promotes, and refuse when the breadboard joins two nets that have different names.+}
@ C3 edit
~ A-ELEC-1 MUST turn each rail in use into a named net: GND when it holds a ground pin, the supply pin's voltage ("5V", "3V3") when [-it-]{+its+} [-holds-]{+supply pins have+} one [-supply pin,-]{+voltage,+} and otherwise the name the member gives in the [-dialog.-]{+dialog; a name that another net already has is refused. A rail without a net that holds a single lead connects nothing and is not asked about.+}
@ C4 edit
~ A-UI-1 MUST ask for board size, copper sides, machine and bit, parts side and priority in one dialog, starting with Fit to parts, Single-sided, the [-project's -]CNC [-and-]{+that+} [-its-]{+is+} [-isolation-]{+marked+} [-bit,-]{+for circuit boards, the finest V-bit of the space with a known tip width (without one, 30° with a tip of 0.1 mm),+} Bare side and Fewest jumpers.
@ C5 edit
~ A-PROF-1 MUST supply the stock blanks, at least 70 × 50 mm and 100 × 70 [-mm.-]{+mm; their thickness of 1.6 mm is marked as not confirmed.+}
@ C6 edit
~ A-ELEC-1 MUST place the parts in the arrangement they had on the breadboard, centred on the board and with one scale per axis of at most 1, the largest at which every part outline {+and pad +}stays 2 mm inside the board [-edge.-]{+edge; with the parts on the copper side the arrangement is mirrored.+}
@ C7 edit
~ A-ELEC-1 MUST put parts that are not on the breadboard in a free place beside the others, and list [-them.-]{+them; parts that no board takes, because they have no footprint or are wired beside the board, are listed apart.+}
@ C10 edit
~ A-ELEC-1 MUST place the parts of a promoted perfboard on its holes in their breadboard arrangement, with every connection [-unmade.-]{+unmade, and refuse when two legs would share a hole.+}

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,2 +8,2 @@
 Given rails in use that hold U1's 5V pin and U1's GND pin and have no net, when the breadboard is promoted, then the nets are named 5V and GND.
-Given a rail that holds only resistor leads, then promoting without a name returns `rail_needs_name` with that rail, and with the name "VMOT" creates that net.
+Given a rail that holds only resistor leads, then promoting without a name returns `rail_needs_name` with that rail, and with the name "VMOT" creates that net; the name of another net is refused.
--- a/TC-3.md
+++ b/TC-3.md
@@ -8,3 +8,3 @@
 When the night light is promoted to 30 × 20 mm, then it is refused with a smallest size of at least 43 mm on the longer side, the length of a Nano.
-Given a circuit with C1 not on the breadboard, then C1 is on the new board, overlaps no part, and is listed.
+Given a circuit with a second photoresistor LDR2 not on the breadboard, then LDR2 is on the new board, overlaps no part, and is listed.
 When it is promoted to a perfboard that fits the parts, then every pin is on a hole, the relative hole distances equal the breadboard's, and 10 connections are unmade.
--- a/prose.md
+++ b/prose.md
@@ -8,3 +8,3 @@
 | Copper sides | Single-sided |
-| Machine and bit | the project's CNC and its isolation bit; the resulting trace rules are shown |
+| Machine and bit | the CNC that is marked for circuit boards, and the finest V-bit of the space with a known tip width; the resulting trace rules are shown |
 | Parts side | Bare side, soldered on the copper side |
@@ -18,2 +18,11 @@
 
+**As built (#129).**
+
+- The machine is not stored with the board. It is only used to say when the board is larger than its travel; Mill this board asks for the machine again or takes the one that is marked.
+- Smallest board acts only together with Fit to parts: it draws the parts together as far as they do not touch. A blank is not tried turned by 90°.
+- Nets that the breadboard joins can get another name, and a wire of the breadboard then shows that name; no wire, part or hole of it changes.
+- A rail name that exists gets a number when HackCAD chose it, such as "GND 2", and is refused when the member typed it.
+- No auto layout follows yet (#131).
+- The library has no capacitor, so the test for a part beside the breadboard uses a second photoresistor.
+
 **Verification.** Core tests promote the night light to both kinds of board. A shell test does step 7 of the tutorial.
```
