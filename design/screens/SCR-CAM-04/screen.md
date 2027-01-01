---
id: SCR-CAM-04
title: Setup sheet
status: active
version: pending
rev: 5
maturity: draft
area: CAM
kind: Printed page
serves: [F-CAM-5, F-CAM-1 (E2 E4)]
satisfies: [F-CAM-5.AC6, F-CAM-1.AC5]
hash: 55ae5ab13dfd
pins: [definition@0.12.4]
refs: [DLG-CAM-02, DLG-CAM-03]
---

E1: Title | job and files | Project, job, machine, date and size of the blank, and a line for the member; the files in the order they run with their run times; "DRY RUN" in large letters when the files are dry-run files, with "These files run in air above the blank, with the spindle off. They cut nothing."
E2: Zero picture | job | For each setup the blank from above as it lies in the setup, with the zero marked, its edges named and the pins where they stand; below it "Free space needed from the zero" to the right, left, back and front, up and down
E3: Steps | job, machine and files | Numbered, for each setup: turn the blank and put it on the pins, fix it to the board, fit each bit from its drawer with the spindle off, touch off or let the machine measure, and which file runs which cuts; they follow the way the machine takes its files
E4: Flip step | setup | Three pictures, before, halfway and after, with the front edge marked, and the sentence of DLG-CAM-02 with the result of the pin check below it; as a step "Turn the blank over so that the front edge goes to the back. Put it on the two pins."
E5: Bits | job tools | Number, name, drawer, spindle speed and how far it sticks out
E6: Safety check | fixed text and profile | Eye and ear protection, clamps and screws clear of the path, emergency stop within reach with somebody at it for the whole run, another person present for a first run, when the spindle is switched by hand, and that HackCAD cannot see the blank on the machine or the clamps; for a job with an isolation a second box "For a circuit board": the blank flat and measured, dust extraction and a mask, and the nets tested with a meter afterwards
E7: Print | - | Letter or A4, with the pages shown and their number, Print and Close; it says whether the sheet belongs to the files that were saved last
S1: state too long: the job does not fit one page → it goes on on the next page, and every page has its number
S2: state blocked: the job cannot be posted → "NOT READY TO RUN" at the top of the sheet, with what is in the way, and Print is absent
S3: state machine untested: no air-cut test confirms the machine → a sentence in bold below the title that nobody has checked its directions, units and lengths on the machine itself, and to run that test before cutting
I1: entry: Setup sheet in the toolbar, or after saving in DLG-CAM-03
A1: Printed in black on white; nothing depends on colour
