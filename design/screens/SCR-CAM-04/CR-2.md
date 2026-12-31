---
id: SCR-CAM-04.CR-2
target: SCR-CAM-04
kind: revision
version: pending
date: 2026-12-31
issue: 94
summary: "as built (#94): one page for every setup with the turn in words and three pictures and the pin check, marked NOT READY TO RUN; the rest of the sheet comes with #96"
pins: [definition@0.12.4]
from: e17630a378af
to: 1b3a7c6ca467
---

## Clauses

@ E1 edit
~ Title | job | Project, [-machine,-]{+job, setup, machine and+} date, [-member,-]{+and a line for the member;+} file names, and "DRY RUN" in large letters when the files are dry-run {+files, come with the +}files{+ for the machine (#96)+}
@ E2 edit
~ Zero picture | job | The blank from above {+as it lies in the setup, +}with the zero marked, its edges [-named,-]{+named+} and{+ the pins where they stand;+} the clear space needed from zero in X, Y and Z{+ comes with #96+}
@ E3 replace
- Steps | job | Numbered: fix the blank, fit the first bit, touch off, run file A, flip, run file B
+ Steps | job | Numbered, for each setup on a page of its own: turn the blank and put it on the pins, fix it to the board, touch off, and each cut with its bit; running a file comes with #96
@ E4 edit
~ Flip step | setup | [-Picture-]{+Three pictures, before, halfway+} and [-words:-]{+after, with the front edge marked, and the sentence of DLG-CAM-02 with the result of the pin check below it; as a step+} "Turn the blank over so that the front edge goes to the back. Put it on the two pins."
@ E5 edit
~ Bits | job tools | Number, shop [-name,-]{+name+} [-drawer,-]{+and drawer;+} spindle speed and how much must stick out of the collet{+ come with #96+}
@ E6 edit
~ Safety check | fixed text and profile | Eye and ear protection, clamps clear of the path, emergency stop within reach, someone else present for a first run, and spindle switched off by hand where the machine needs [-it-]{+it; not built before #96, as nothing can be run yet+}
@ E7 replace
- Print | - | Letter or A4, one page
+ Print | - | Letter or A4, with the pages shown and their number; Print comes with #96, until then the window only has Close
@ S1 edit
~ state too long: [-the-]{+a+} [-job-]{+setup+} does not fit one page → [-steps-]{+what+} [-stay-]{+does not fit goes+} on [-page 1 and-]{+on+} the [-bit list continues on-]{+next+} page[- 2, with "1 of 2"-]
@ S2 edit
~ state blocked: the job cannot be [-posted-]{+posted, which is every job before #96+} → the sheet [-can-]{+is+} [-be previewed-]{+shown+} with "NOT READY TO RUN" [-across-]{+at+} [-it,-]{+the top of each page,+} and not printed

## Files

```diff
--- a/flip.svg
+++ b/flip.svg
@@ -1 +1 @@
-<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 450 176" width="450" height="176" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="450" height="176" fill="#fff"/><path d="M9.5 96L104.1 150.6L104.1 145.9L9.5 91.3z" fill="#fff" stroke="#000" stroke-width="1.2"/><path d="M104.1 150.6L171.6 111.6L171.6 106.9L104.1 145.9z" fill="#fff" stroke="#000" stroke-width="1.2"/><path d="M9.5 91.3L104.1 145.9L171.6 106.9L77 52.3z" fill="#fff" stroke="#000" stroke-width="1.2"/><path d="M23.5 96.8L27.1 98.9L90.1 62.5L86.5 60.4z" fill="none" stroke="#000" stroke-width="0.8"/><path d="M91 135.8L94.6 137.9L157.7 101.5L154 99.4z" fill="none" stroke="#000" stroke-width="0.8"/><path d="M89.4 103.7L90.5 102.8L90.8 101.7L90.5 100.7L89.4 99.8L87.9 99.2L86.1 99L84.2 99.2L82.7 99.8L81.6 100.7L81.3 101.7L81.6 102.8L82.7 103.7L84.2 104.3L86.1 104.5L87.9 104.3z" fill="#000" stroke="#000" stroke-width="1"/><text x="42.8" y="141.3" text-anchor="middle" font-size="12" fill="#000" font-weight="700">Front edge</text><text x="154.3" y="71.6" text-anchor="middle" font-size="12" fill="#000">Back edge</text><circle cx="44.4" cy="72.5" r="3" fill="#000"/><circle cx="136.7" cy="125.8" r="3" fill="#000"/><path d="M196 62q20-26 42 0" fill="none" stroke="#000" stroke-width="3"/><path d="M243 70l-13-7 11-8z"/><path d="M253.5 96L348.1 150.6L348.1 145.9L253.5 91.3z" fill="#fff" stroke="#000" stroke-width="1.2"/><path d="M348.1 150.6L415.6 111.6L415.6 106.9L348.1 145.9z" fill="#fff" stroke="#000" stroke-width="1.2"/><path d="M253.5 91.3L348.1 145.9L415.6 106.9L321 52.3z" fill="#fff" stroke="#000" stroke-width="1.2"/><path d="M354.8 105.6L357.9 103.4L360.1 100.8L361.2 98L361.2 95.1L360.1 92.3L357.9 89.7L354.8 87.4L350.9 85.6L346.4 84.4L341.6 83.7L336.6 83.7L331.7 84.4L327.2 85.6L323.3 87.4L320.2 89.7L318 92.3L316.9 95.1L316.9 98L318 100.8L320.2 103.4L323.3 105.6L327.2 107.4L331.7 108.7L336.6 109.3L341.6 109.3L346.4 108.7L350.9 107.4z" fill="none" stroke="#000" stroke-width="1"/><path d="M342.4 98.5L343.5 97.6L343.8 96.5L343.5 95.5L342.4 94.6L340.9 94L339.1 93.8L337.2 94L335.7 94.6L334.6 95.5L334.3 96.5L334.6 97.6L335.7 98.5L337.2 99.1L339.1 99.3L340.9 99.1z" fill="#000" stroke="#000" stroke-width="1"/><text x="286.8" y="141.3" text-anchor="middle" font-size="12" fill="#000">Back edge</text><text x="398.3" y="71.6" text-anchor="middle" font-size="12" fill="#000" font-weight="700">Front edge</text><circle cx="288.4" cy="72.5" r="3" fill="#000"/><circle cx="380.7" cy="125.8" r="3" fill="#000"/></svg>
\ No newline at end of file
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 560 190" width="560" height="190" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="560" height="190" fill="#fff"/><path d="M9.5 96L104.1 150.6L104.1 145.9L9.5 91.3z" fill="#fff" stroke="#000" stroke-width="1.2"/><path d="M104.1 150.6L171.6 111.6L171.6 106.9L104.1 145.9z" fill="#fff" stroke="#000" stroke-width="1.2"/><path d="M9.5 91.3L104.1 145.9L171.6 106.9L77 52.3z" fill="#fff" stroke="#000" stroke-width="1.2"/><path d="M23.5 96.8L27.1 98.9L90.1 62.5L86.5 60.4z" fill="none" stroke="#000" stroke-width="0.8"/><path d="M91 135.8L94.6 137.9L157.7 101.5L154 99.4z" fill="none" stroke="#000" stroke-width="0.8"/><path d="M89.4 103.7L90.5 102.8L90.8 101.7L90.5 100.7L89.4 99.8L87.9 99.2L86.1 99L84.2 99.2L82.7 99.8L81.6 100.7L81.3 101.7L81.6 102.8L82.7 103.7L84.2 104.3L86.1 104.5L87.9 104.3z" fill="#000" stroke="#000" stroke-width="1"/><text x="42.8" y="141.3" text-anchor="middle" font-size="12" fill="#000" font-weight="700">Front edge</text><text x="154.3" y="71.6" text-anchor="middle" font-size="12" fill="#000">Back edge</text><circle cx="44.4" cy="72.5" r="3" fill="#000"/><circle cx="136.7" cy="125.8" r="3" fill="#000"/><path d="M9.5 91.3L104.1 145.9" stroke="#000" stroke-width="3"/><g transform="translate(155 0)"><path d="M43.2 32.8L137.8 87.4L141.2 85.4L46.6 30.8z" fill="#fff" stroke="#000" stroke-width="1.2"/><path d="M137.8 87.4L141.2 85.4L141.2 163.4L137.8 165.4z" fill="#fff" stroke="#000" stroke-width="1.2"/><path d="M43.2 32.8L137.8 87.4L137.8 165.4L43.2 110.8z" fill="#fff" stroke="#000" stroke-width="1.2"/><path d="M43.2 32.8L137.8 87.4" stroke="#000" stroke-width="3"/><circle cx="44.6" cy="72.6" r="3" fill="#000"/><circle cx="136.4" cy="125.6" r="3" fill="#000"/><text x="112" y="50" text-anchor="middle" font-size="12" font-weight="700">Front edge</text></g><g transform="translate(115 0)"><path d="M253.5 96L348.1 150.6L348.1 145.9L253.5 91.3z" fill="#fff" stroke="#000" stroke-width="1.2"/><path d="M348.1 150.6L415.6 111.6L415.6 106.9L348.1 145.9z" fill="#fff" stroke="#000" stroke-width="1.2"/><path d="M253.5 91.3L348.1 145.9L415.6 106.9L321 52.3z" fill="#fff" stroke="#000" stroke-width="1.2"/><path d="M354.8 105.6L357.9 103.4L360.1 100.8L361.2 98L361.2 95.1L360.1 92.3L357.9 89.7L354.8 87.4L350.9 85.6L346.4 84.4L341.6 83.7L336.6 83.7L331.7 84.4L327.2 85.6L323.3 87.4L320.2 89.7L318 92.3L316.9 95.1L316.9 98L318 100.8L320.2 103.4L323.3 105.6L327.2 107.4L331.7 108.7L336.6 109.3L341.6 109.3L346.4 108.7L350.9 107.4z" fill="none" stroke="#000" stroke-width="1"/><path d="M342.4 98.5L343.5 97.6L343.8 96.5L343.5 95.5L342.4 94.6L340.9 94L339.1 93.8L337.2 94L335.7 94.6L334.6 95.5L334.3 96.5L334.6 97.6L335.7 98.5L337.2 99.1L339.1 99.3L340.9 99.1z" fill="#000" stroke="#000" stroke-width="1"/><text x="286.8" y="141.3" text-anchor="middle" font-size="12" fill="#000">Back edge</text><text x="398.3" y="71.6" text-anchor="middle" font-size="12" fill="#000" font-weight="700">Front edge</text><circle cx="288.4" cy="72.5" r="3" fill="#000"/><circle cx="380.7" cy="125.8" r="3" fill="#000"/><path d="M321 52.3L415.6 106.9" stroke="#000" stroke-width="3"/></g><text x="10" y="18" font-size="12">1 Before</text><text x="196" y="18" font-size="12">2 Halfway</text><text x="370" y="18" font-size="12">3 After</text></svg>
\ No newline at end of file
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -9,5 +9,6 @@
       VStack(alignment: .leading, spacing: 4) {
-        HStack { Text("Setup sheet · router-table-top").font(.title2).bold(); Spacer(); Text("DRY RUN").font(.largeTitle).bold() }
+        Text("Setup sheet · router-table-top · Job 1 · B").font(.title2).bold()
         Text("Shapeoko 3 XL · 14 Dec 2026 · Member: ____________________")
-        Text("Files: router-table-top_A.nc and router-table-top_B.nc")
+        Text("NOT READY TO RUN").font(.largeTitle).bold()
+        Text("There are no files for the machine yet. This sheet shows how the blank lies, how it is turned and where the pins are.")
       }
@@ -19,3 +20,3 @@
       VStack(alignment: .leading, spacing: 6) {
-        HStack(spacing: 6) { Text("Zero: top, front-left corner").bold(); Callout(2) }
+        HStack(spacing: 6) { Text("Zero").bold(); Callout(2) }
         VStack(alignment: .leading, spacing: 4) {
@@ -29,9 +30,8 @@
         VStack(alignment: .leading, spacing: 9) {
-          Text("1  Fix the blank to the spoilboard, outside the part outline")
-          Text("2  Fit the first bit: T3, 1/8 in flat")
-          Text("3  Touch off at zero")
-          Text("4  Run file A. Change the bit at each pause")
-          Text("5  Flip the blank as shown below")
-          Text("6  Fit the bit T1 and touch off Z on the new top")
-          Text("7  Run file B")
+          Text("1. Take the blank off the board and put the pins into their holes in the board.")
+          Text("2. Turn the blank over so that the front edge goes to the back. Put it on the two pins.")
+          Text("3. Fix the blank to the board. Keep clamps and screws away from what is cut.")
+          Text("4. Touch off the bit at the zero that the picture shows.")
+          Text("5. Pocket · recess with T1, 1/4 in flat upcut")
+          Text("6. Outline with T1, 1/4 in flat upcut")
         }
@@ -41,6 +41,7 @@
     VStack(alignment: .leading, spacing: 6) {
-      HStack(spacing: 6) { Text("Step 5: flip").bold(); Callout(4) }
-      HStack(alignment: .center, spacing: 18) {
-        Image("SCR-CAM-04/flip.svg").resizable().frame(width: 400, height: 156)
-        Text("Turn the blank over so that the front edge goes to the back. Put it on the two pins.").font(.title3).bold().frame(width: 270)
+      HStack(spacing: 6) { Text("How to turn the blank").bold(); Callout(4) }
+      VStack(alignment: .leading, spacing: 4) {
+        Image("SCR-CAM-04/flip.svg").resizable().frame(width: 472, height: 160)
+        Text("Turn the blank over so that the front edge goes to the back.").bold()
+        Text("Pin holes line up")
       }
@@ -76,4 +77,4 @@
       FormLayout { FormRow("Paper:") { ComboBox(items: ["Letter", "A4"], currentText: "Letter") } }
-      Text("One page").foregroundStyle(.secondary)
-      PushButton("Print", default: true)
+      Text("2 pages").foregroundStyle(.secondary)
+      HStack(spacing: 8) { PushButton("Print"); PushButton("Close", default: true) }
     }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
-Carries the whole procedure to the machine on one page.
+Carries the whole procedure to the machine, one page for each setup.
+
+**As built (#94).** The sheet shows how the blank lies in each setup, where the zero and the pins are and how the blank is turned. It cannot be printed yet, because a page beside the machine must not look ready while there are no files to run. A setup has a page of its own, so that the member turns the page when the blank is turned. Speeds, file names, clear space and the safety check follow with the files for the machine (#96); the mockup already has room for them.
--- a/zero.svg
+++ b/zero.svg
@@ -1 +1 @@
-<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 360 262" width="360" height="262" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="360" height="262" fill="#fff"/><path d="M39.3 231L320.7 231L320.7 30L39.3 30z" fill="none" stroke="#000" stroke-width="2"/><path d="M46 224.3L314 224.3L314 36.7L46 36.7z" fill="none" stroke="#000" stroke-width="1" stroke-dasharray="5 3"/><path d="M74.5 224.3L74.5 36.7L84.5 36.7L84.5 224.3z" fill="none" stroke="#000" stroke-width="0.8"/><path d="M275.5 224.3L275.5 36.7L285.5 36.7L285.5 224.3z" fill="none" stroke="#000" stroke-width="0.8"/><circle cx="180" cy="143.9" r="10" fill="none" stroke="#000"/><circle cx="42.6" cy="130.5" r="3.6" fill="#000"/><circle cx="317.4" cy="130.5" r="3.6" fill="#000"/><circle cx="39.3" cy="231" r="9" fill="#fff" stroke="#000" stroke-width="2"/><path d="M25.3 231h28M39.3 217v28" stroke="#000" stroke-width="1.6"/><text x="51.3" y="255" text-anchor="start" font-size="14" fill="#000" font-weight="700">Zero</text><text x="180" y="20" text-anchor="middle" font-size="12" fill="#000">Back</text><text x="180" y="251" text-anchor="middle" font-size="12" fill="#000" font-weight="700">Front</text><text x="28" y="130.5" text-anchor="middle" font-size="12" fill="#000" transform="rotate(-90 28 130.5)">Left</text><text x="338.7" y="130.5" text-anchor="middle" font-size="12" fill="#000" transform="rotate(-90 338.7 130.5)">Right</text><text x="188" y="95.7" text-anchor="middle" font-size="12" fill="#000">21 × 15 in, 3/4 in MDF</text></svg>
\ No newline at end of file
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 360 262" width="360" height="262" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="360" height="262" fill="#fff"/><path d="M39.3 231L320.7 231L320.7 30L39.3 30z" fill="none" stroke="#000" stroke-width="2"/><path d="M46 224.3L314 224.3L314 36.7L46 36.7z" fill="none" stroke="#000" stroke-width="1" stroke-dasharray="5 3"/><circle cx="180" cy="117.1" r="36" fill="none" stroke="#000"/><circle cx="180" cy="117.1" r="10" fill="none" stroke="#000"/><circle cx="42.6" cy="130.5" r="3.6" fill="#000"/><circle cx="317.4" cy="130.5" r="3.6" fill="#000"/><circle cx="39.3" cy="231" r="9" fill="#fff" stroke="#000" stroke-width="2"/><path d="M25.3 231h28M39.3 217v28" stroke="#000" stroke-width="1.6"/><text x="51.3" y="255" text-anchor="start" font-size="14" fill="#000" font-weight="700">Zero</text><text x="180" y="20" text-anchor="middle" font-size="12" fill="#000">Back</text><text x="180" y="251" text-anchor="middle" font-size="12" fill="#000" font-weight="700">Front of the machine</text><text x="28" y="130.5" text-anchor="middle" font-size="12" fill="#000" transform="rotate(-90 28 130.5)">Left</text><text x="338.7" y="130.5" text-anchor="middle" font-size="12" fill="#000" transform="rotate(-90 338.7 130.5)">Right</text><text x="180" y="60" text-anchor="middle" font-size="12" fill="#000">21 × 15 in, 3/4 in MDF</text></svg>
\ No newline at end of file
```
