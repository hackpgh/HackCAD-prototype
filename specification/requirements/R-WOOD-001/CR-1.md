---
id: R-WOOD-001.CR-1
target: R-WOOD-001
kind: revision
version: pending
date: 2026-12-26
issue: "#73"
summary: "as built (#73): the lumber and sheet goods library, the stock of a project, and the way to a stock from the Parameters panel"
from: 46c9e8306ae6
to: 07cdd43808c3
---

## Clauses

@ meta.design
- [SCR-WOOD-01.E1, SCR-WOOD-01.E6, SCR-WOOD-01.S2, SCR-WOOD-01.S3, SCR-WOOD-01.I3, SCR-WOOD-01.A1, UXR-WOOD-001]
+ [SCR-WOOD-01.E1, SCR-WOOD-01.E6, SCR-WOOD-01.E7, SCR-WOOD-01.E8, SCR-WOOD-01.S2, SCR-WOOD-01.S3, SCR-WOOD-01.I3, SCR-WOOD-01.A1, UXR-WOOD-001]
@ C1 edit
~ A-LIB-1 MUST hold each stock with: name, form (board, rough board or sheet), material, nominal and actual thickness and width, the lengths or sheet size sold, whether it has grain, [-and -]the source of its [-sizes.-]{+sizes, and a note where that source does not confirm a size or leaves it open.+}
@ C4 edit
~ A-LIB-1 MUST ship rough hardwood boards in the thicknesses 4/4, 5/4, 6/4, 8/4 and 12/4 (1, 1 1/4, 1 1/2, 2 and 3 in) for walnut, maple, oak and [-cherry.-]{+cherry, 6 in wide and 96 in long, with the note that boards come in random widths and are to be measured.+}
@ C5 edit
~ A-LIB-1 MUST let a space [-or-]{+and+} a member{+ each+} override the actual sizes of an entry and add entries, [-keeping-]{+the member's own counting before those of+} the [-shipped-]{+space, and keep the+} value{+ below+} to return to.
@ C8 insert after C7
+ A-LIB-1 MUST serve the space's entries from a local copy while the space folder is away, and the member's own entries always.
@ C9 insert after C8
+ A-LIB-1 MUST refuse a change of the space's entries, with the reason, when the space asks for approval and the member cannot give it, or the folder is away or cannot be written to.
@ C10 insert after C9
+ A-LIB-1 MUST ignore a file with a faulty entry and name the file and the field.
@ C11 insert after C10
+ A-UI-1 MUST read and write the stock library in the background, so that the window never waits for a folder.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,11 @@
+---
+id: TC-4
+title: The space folder is away
+verifies: [C8, C9]
+---
+
+GoogleTest.
+
+**Given** a space that set 3/4 in MDF to 0.74 in, and a member who set 1/2 in MDF to 0.49 in,
+**when** the library is read, then read again while the folder is away, and a size is saved for the space,
+**then** both sizes are there both times, the second time marked as offline, and the change is refused with the reason.
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,11 @@
+---
+id: TC-5
+title: A stock of one's own
+verifies: [C5, C10]
+---
+
+GoogleTest.
+
+**Given** a member's folder with a file whose thickness is 0 and one that is not JSON,
+**when** the member adds "Baltic birch, 18 mm", 17.8 × 1525 × 1525 mm, like birch plywood, and then the same name again,
+**then** it is a sheet with grain and these sizes, the second is refused as it is there already, and both faulty files are named, the first with "actual thickness".
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,11 @@
+---
+id: TC-6
+title: Sizes and new stock from the panel
+verifies: [C5, C11]
+---
+
+Qt Test.
+
+**Given** the panel of birch plywood 3/4 in in a project that does not use it,
+**when** 0.69 is saved in My library and then reset, and "MDF half sheet" is added from 3/4 in MDF with a length of 48 in,
+**then** the card reads "actual 0.69 in" and then "actual 0.71 in", the panel "edited · library says 0.71 in" in between, and a card "MDF half sheet" shows 48 × 48 while that of the MDF is as it was.
--- a/prose.md
+++ b/prose.md
@@ -4,3 +4,3 @@
 |---|---|---|
-| 2×4 | 1 1/2 × 3 1/2 in | SRC-15#p6 |
+| 2×4 | 1 1/2 × 3 1/2 in | PS 20 |
 | 1×4 | 3/4 × 3 1/2 in | PS 20 |
@@ -9,10 +9,22 @@
 | 2×10 | 1 1/2 × 9 1/4 in | PS 20 |
-| 3/4 in plywood | 23/32 in thick | SRC-15#p6 |
+| 3/4 in plywood | 23/32 in thick | PS 1-19 |
 | 3/4 in birch plywood | 0.71 in thick | SRC-23#p5 |
-| 3/4 in MDF | 0.75 in thick | SRC-20#p4 |
+| 3/4 in MDF | 0.75 in thick | ANSI A208.2 |
 
-A space or a member can correct a size to match their supplier, or add a stock; the shipped value stays available. Sizes must be above zero. Cards always show the true size under the name.
+A space or a member can correct a size to match their supplier, or add a stock; the value below stays available, so Reset returns to it. The order is: built in, then the space, then the member's own. What is entered for the space goes in at once, unless the space has turned approval on; then only somebody who may approve can change it, and others keep the size in their own library. While the shared folder is away, the last copy of the space's sizes serves. Sizes must be above zero. Cards always show the true size under the name.
 
-**Rationale.** PS 20 is the American Softwood Lumber Standard (dry, surfaced sizes). The remaining table values must be checked against PS 20 when the data file is written; 1/2 and 1/4 in plywood actual sizes (commonly 15/32 and 7/32 in) and the hardwood species list are assumed and to verify against the standard and the space's supplier.
+**Rationale.** The sizes were checked on 2026-12-25 against the published standards, and each entry names its own:
 
-**Verification.** GoogleTest reads the shipped table; Qt Test the cards.
+| Stock | Checked against | Result |
+|---|---|---|
+| Softwood 1×2 to 2×12 | [NIST PS 20-20](https://www.nist.gov/system/files/documents/2021/10/26/PS%2020-20%20Revsion%201%20October%202021.pdf), Table 3, dry | confirmed; the length of 96 in is a choice |
+| Plywood 1/2 and 3/4 in | NIST PS 1-19, Table 10 | confirmed: 15/32 and 23/32 in |
+| Plywood 1/4 in | NIST PS 1-19 | **not confirmed**: 7/32 in is the common value; the standard allows 0.219 to 0.281 in |
+| Birch plywood 3/4 in | ANSI/HPVA HP-1-2024 | **not confirmed by a maker**: 0.71 in (SRC-23#p5) is inside the limits, which allow 0.703 in and more |
+| MDF 1/4, 1/2 and 3/4 in | ANSI A208.2-2022 | confirmed, ± 0.005 in; sheets are often sold a little larger, 49 × 97 in |
+| Hardboard 1/8 and 1/4 in | ANSI A135.4-2012, Table 2 | the nominal values; the standard allows 0.115 to 0.155 and 0.210 to 0.265 in |
+| Rough hardwood 4/4 to 12/4 | NHLA rules, 2023 | thickness confirmed; boards come in random widths, so 6 × 96 in is an assumption |
+
+A size that is not confirmed says so in the panel of the stock. The four kinds of hardwood are a choice, not a standard.
+
+**Verification.** GoogleTest reads the shipped table and the files of a space and a member; Qt Test the cards and the panel. TC-M1 needs the rack of the shop and has not been done.
```
