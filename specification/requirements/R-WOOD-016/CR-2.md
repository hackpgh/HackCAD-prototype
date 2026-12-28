---
id: R-WOOD-016.CR-2
target: R-WOOD-016
kind: correction
version: pending
date: 2026-12-27
issue: "#81"
summary: "as built (#81): the list is a view of the core and so is its CSV; texts that a spreadsheet would run as a formula get an apostrophe; glue-ups by their boards, turned parts by their blank, copies counted; parts made another way are named below the list"
from: 824f32614c7b
to: f9cf878b9e23
---

## Clauses

@ C6 edit
~ [-A-XCH-1-]{+A-WOOD-1+} MUST write the list as CSV in UTF-8 with a header row, one row per line, quoted where needed, and sizes both as fractions and as {+decimals; a project in millimetres has only the +}decimals.
@ C8 insert after C7
+ A-WOOD-1 MUST put an apostrophe before a text in the CSV whose first visible character is =, +, - or @, with tabs and line breaks written as spaces, so that no spreadsheet runs a name as a formula.
@ C9 insert after C8
+ A-WOOD-1 MUST list a panel from boards as its boards, a turned part by its blank, and each copy of a pattern.
@ C10 insert after C9
+ A-UI-1 MUST name below the list the parts from a stock that are made another way, and those that cannot be computed.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,11 @@
+---
+id: TC-5
+title: A name is no formula
+verifies: [C8]
+---
+
+GoogleTest.
+
+**Given** parts named `=1+1`, `+1`, `-1`, `@x` and one that starts with a space or a line break before such a character,
+**when** the list is saved as CSV,
+**then** each of these texts starts with an apostrophe and stands in one cell, and other names are unchanged.
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,11 @@
+---
+id: TC-6
+title: Boards, blanks and copies
+verifies: [C9]
+---
+
+GoogleTest.
+
+**Given** a panel 22 × 44 in glued up from walnut 4/4, a round leg turned from a blank of 2 1/4 × 2 1/4 × 18 1/4 in, and a shelf repeated 4 times by a pattern,
+**when** the lists are made,
+**then** they have the four boards of the panel, the leg at the size of its blank, and Shelf × 4.
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,11 @@
+---
+id: TC-7
+title: Made another way
+verifies: [C10]
+---
+
+Qt Test.
+
+**Given** a side that is cut, a foot cut from a stock, and a bracket without a stock,
+**when** the foot and the bracket get the process print,
+**then** the line below the list reads "Made another way, not listed: Foot", and the foot has no row.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** The cut list is worked out from the parts each time, so it is never out of date. Parts are grouped by stock; equal ones share a row with a quantity, such as "Leg × 4". Each row has the part, quantity, thickness, width, length (along the grain), grain and notes, with the largest parts first. "Rough sizes" adds 1/4 in of thickness and 1 in of length for milling, for rough boards only. A part that has no stock yet is listed apart with "Pick a stock". Clicking a row selects its parts in the model, and the reverse. The list can be saved as CSV, with sizes as fractions and as decimals.
+**Requirement.** The cut list is worked out from the parts each time, so it is never out of date. Parts are grouped by stock; equal ones share a row with a quantity, such as "Leg × 4". Each row has the part, quantity, thickness, width, length (along the grain), grain and notes, with the largest parts first. "Rough sizes" adds 1/4 in of thickness and 1 in of length for milling, for rough boards only. A part that has no stock yet is listed apart with "Pick a stock". Clicking a row selects its parts in the model, and the reverse. The list can be saved as CSV, with sizes as fractions and as decimals, or only as decimals in a project in millimetres. A panel glued up from boards is listed as its boards, and a turned part as the blank it is turned from. Parts that are printed, routed on a CNC machine or made in another way are not in the list; a line below names those that have a stock, so that nobody misses one.
 
@@ -4,2 +4,4 @@
 
+**As built (#81).** The rows are worked out by the view `cut_list` and the file by `cut_list_csv`. Names that members type could start with a character that a spreadsheet takes for a formula, so such a text gets an apostrophe in front; this also applies to notes such as "+1 in tenon". Decimals have at most three places. A spreadsheet can still take a fraction such as 3/4 for a date; the columns with decimals are there for calculating. The insert of an inlay is made on the CNC machine and is therefore named below the list; it is listed once its process is set to cut. A row is named after its first part, even when the others have different names.
+
 **Verification.** GoogleTest on the tutorials' parts; Qt Test for selection.
```
