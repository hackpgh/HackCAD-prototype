---
id: R-ELEC-004.CR-1
target: R-ELEC-004
kind: correction
version: pending
date: 2026-12-28
issue: "#119"
summary: "as built (#119): two more reasons, off_grid for legs that miss the 2.54 mm grid and lead_span for leads that are too short or too long; a two-row part turns across the channel by itself; known limits"
from: 8677db4ae310
to: abf55eab44d4
---

## Clauses

@ C1 edit
~ A-ELEC-1 MUST snap a part being placed so that its first pin is on the nearest hole, {+turning a two-row part across the channel when that is the way it fits, +}and report for each pin the hole it lands in and whether that hole is good.
@ C2 edit
~ A-ELEC-1 MUST report a placement as not allowed with one of these reasons: `off_board`, `hole_used`, `not_straddling` (a two-row part with both rows in the same half of a breadboard), [-or -]`shorted` (two pins that the part does not join inside land in one joined [-group).-]{+group), `off_grid` (the pins do not match a 2.54 mm grid), or `lead_span` (the leads are too short or too long for the holes).+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -11 +11,2 @@
 When a 14-pin chip with rows 7.62 mm apart is tried with both rows between a and e, then the reason is `not_straddling`; every refused try leaves the layout byte-identical.
+When a JST PH socket is tried, whose pins are 2 mm apart, then the reason is `off_grid`.
--- a/TC-2.md
+++ b/TC-2.md
@@ -9,2 +9,2 @@
 When its leads are in a18 and a22, then it is placed, its span is 4 holes, and the list no longer holds R1; one undo puts it back.
-When the second lead is asked to go to a31 or to a19, then the request is refused (off the board, and shorter than the shortest span).
+When the second lead is asked to go to a31 or to a19, then the request is refused with `off_board` and `lead_span`.
--- a/TC-3.md
+++ b/TC-3.md
@@ -7,3 +7,3 @@
 Qt Test.
-Given the breadboard view, when a Nano is dragged to columns 1 to 15, then the hovered state lists 30 good holes, the marks update within 50 ms of the pointer event, and after the drop the panel reads "All 30 legs land in free holes".
+Given the breadboard view, when a Nano is dragged to columns 1 to 15, then the hovered state lists 30 good holes, the marks update within 50 ms of the pointer event, and after the drop the panel reads "All 30 legs land in free holes". For a part with two legs it reads "Both legs land in free holes".
 When R1 is dragged upright over column 18, then the ghost state is "not allowed" and the pointer text is "Both leads of R1 are in column 18, so it does nothing."; releasing the mouse adds nothing.
--- a/prose.md
+++ b/prose.md
@@ -7,2 +7,4 @@
 - a two-row part such as a chip does not straddle the centre channel;
+- its legs do not match holes 2.54 mm apart, as with a USB-C socket or a barrel jack: such a part needs an adapter board;
+- the leads of a two-lead part are too short or too long for the two holes;
 - two legs that must stay apart land in holes that are joined, so the part would be shorted.
@@ -11,3 +13,3 @@
 
-Resistors, diodes and other two-lead parts stretch: the second lead can go to any hole within the part's shortest and longest lead span. The span is shown, for example "R1 · 4 holes" from column 18 to column 22. Parts can also be picked from the Parts to place list, which empties as they land. The panel confirms the result, for example "All 30 legs land in free holes".
+Resistors, diodes and other two-lead parts stretch: the second lead can go to any hole within the part's shortest and longest lead span. The span is shown, for example "R1 · 4 holes" from column 18 to column 22. Parts can also be picked from the list Not on the board yet, which empties as they land. The panel confirms the result, for example "All 30 legs land in free holes".
 
@@ -15,2 +17,4 @@
 
+Three limits are known. Holes under the body of a part are not blocked, only the holes its legs use. A part that joins two nets by standing in one column with another part is not refused: pointing at the hole shows both nets. On a stripboard a part with two rows of legs across the same strips, such as the Nano, counts as shorted, because strips cannot be cut in the app yet (#127). The shortest and longest lead spans of the resistor, the LED and the photoresistor are our own judgement.
+
 **Verification.** Core tests try each reason with a Nano, a resistor and an LED. Shell tests replay steps 2 to 4 of the night light tutorial.
```
