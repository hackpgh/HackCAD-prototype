---
id: SCR-CAM-04
title: Setup sheet
status: active
version: pending
rev: 2
maturity: draft
area: CAM
kind: Printed page
serves: [F-CAM-5, F-CAM-1 (E2 E4)]
satisfies: [F-CAM-5.AC6, F-CAM-1.AC5]
hash: 1b3a7c6ca467
pins: [definition@0.12.4]
refs: [DLG-CAM-02, DLG-CAM-03]
---

E1: Title | job | Project, job, setup, machine and date, and a line for the member; file names, and "DRY RUN" in large letters when the files are dry-run files, come with the files for the machine (#96)
E2: Zero picture | job | The blank from above as it lies in the setup, with the zero marked, its edges named and the pins where they stand; the clear space needed from zero in X, Y and Z comes with #96
E3: Steps | job | Numbered, for each setup on a page of its own: turn the blank and put it on the pins, fix it to the board, touch off, and each cut with its bit; running a file comes with #96
E4: Flip step | setup | Three pictures, before, halfway and after, with the front edge marked, and the sentence of DLG-CAM-02 with the result of the pin check below it; as a step "Turn the blank over so that the front edge goes to the back. Put it on the two pins."
E5: Bits | job tools | Number, shop name and drawer; spindle speed and how much must stick out of the collet come with #96
E6: Safety check | fixed text and profile | Eye and ear protection, clamps clear of the path, emergency stop within reach, someone else present for a first run, and spindle switched off by hand where the machine needs it; not built before #96, as nothing can be run yet
E7: Print | - | Letter or A4, with the pages shown and their number; Print comes with #96, until then the window only has Close
S1: state too long: a setup does not fit one page → what does not fit goes on on the next page
S2: state blocked: the job cannot be posted, which is every job before #96 → the sheet is shown with "NOT READY TO RUN" at the top of each page, and not printed
I1: entry: Setup sheet in the toolbar, or after saving in DLG-CAM-03
A1: Printed in black on white; nothing depends on colour
