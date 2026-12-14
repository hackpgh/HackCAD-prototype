---
id: SCR-CAM-04
title: Setup sheet
status: active
version: 0.1.0
rev: 0
maturity: draft
area: CAM
kind: Printed page
serves: [F-CAM-5, F-CAM-1 (E2 E4)]
satisfies: [F-CAM-5.AC6, F-CAM-1.AC5]
hash: 621fccc499ae
pins: [definition@0.2.0]
---

E1: Title | job | Project, machine, date, member, file names, and "DRY RUN" in large letters when the files are dry-run files
E2: Zero picture | job | The blank from above with the zero marked, its edges named, and the clear space needed from zero in X, Y and Z
E3: Steps | job | Numbered: fix the blank, fit the first bit, touch off, run file A, flip, run file B
E4: Flip step | setup | Picture and words: "Turn the blank over so that the front edge goes to the back. Put it on the two pins."
E5: Bits | job tools | Number, shop name, drawer, spindle speed and how much must stick out of the collet
E6: Safety check | fixed text and profile | Eye and ear protection, clamps clear of the path, emergency stop within reach, someone else present for a first run, and spindle switched off by hand where the machine needs it
E7: Print | - | Letter or A4, one page
S1: state too long: the job does not fit one page → steps stay on page 1 and the bit list continues on page 2, with "1 of 2"
S2: state blocked: the job cannot be posted → the sheet can be previewed with "NOT READY TO RUN" across it, and not printed
I1: entry: Setup sheet in the toolbar, or after saving in DLG-CAM-03
A1: Printed in black on white; nothing depends on colour
<!-- file: prose.md -->
Carries the whole procedure to the machine on one page.
