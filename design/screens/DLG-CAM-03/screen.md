---
id: DLG-CAM-03
title: Post G-code
status: active
version: pending
rev: 6
maturity: draft
area: CAM
kind: Dialog
serves: [F-CAM-5]
satisfies: [F-CAM-5.AC1, F-CAM-5.AC2, F-CAM-5.AC3, F-CAM-5.AC4, F-CAM-5.AC5]
hash: 06391fe89b15
pins: [definition@0.12.4]
refs: [DLG-CAM-04, SCR-CAM-03]
---

E1: Machine and method | profile | "Shapeoko 3 XL · one file for each setup, with a pause for each bit", or "one file for each bit"
E2: File list | job and profile | Names in the order they run, with the setup, bits and run time; it always holds the whole job, and a cut that is switched off is named in the notes above the folder
E3: Summary preview | each file's header | How the selected file starts, under "starts with" and its name: dry run, project, setup, machine, units, blank, zero, bits and turn
E4: Dry run | member and machine | Check box with "Runs the whole job in air, spindle off, 10 mm or more above the blank." On until the member has confirmed a dry run on this machine, with "On because nobody has confirmed a dry run of yours on this machine yet."; when off it says "The files cut for real: the spindle turns and the bit goes into the blank."
E5: Reasons list | posting checks | Replaces E2, E3 and E6 when posting is blocked; each line says what is wrong and has a button that opens the place to fix it: Simulate, Go to the move, Open the cut, Open the setup, Open Job setup or Choose the machine
E6: Folder | space setting | The folder cnc in the space's folder when there is one, otherwise the space's or the project's folder, with Change folder; above it what HackCAD cannot see or did not check, and that the member stays at the machine with the stop within reach
E7: Save files | - | Writes all the files, or none
E8: The dry run went well | member | Check box shown after dry-run files were saved for this machine; a change of the machine's profile that changes what a file does takes the confirmation back
S1: state blocked: at least one reason → "This job cannot be posted yet" with E5; Save files is absent, not just greyed
S2: state machine not ready: values are missing → every missing value by name, with Choose the machine, which opens Job setup, where Finish setup opens the machine setup (DLG-CAM-04)
S3: state ready: no reasons → files listed and Save files available
S4: state saved: files written → names and folder, with Open folder and Print setup sheet
S5: state write error: the folder cannot be written → "Nothing was saved" with the cause and Change folder
S6: state older files: the job changed after posting → the date of the files, and "no longer match this job. Do not run them."
S7: state files left: files of an earlier post are still there and this post does not replace them → their names: in the warning colour "no longer matching this job" with "Do not run them." for old ones, and "Also there from an earlier post of the same job" with "Look at the name before you start a file." for the others
S8: state machine untested: no air-cut test confirms the machine → in the warning colour above the files, that nobody has checked its directions, units and lengths on the machine itself, and to run that test before cutting; Save files stays available
I1: entry: Post G-code in the toolbar or in SCR-CAM-03; it can always be opened, so that the reasons can be read; the job is checked again each time and whenever a choice changes
I2: Turning Dry run off before E8 is ticked asks "Cut for real on your first run?" with Keep dry run as the default and Cut for real as the other button; the question repeats S8 where it applies; the answer counts for this dialog only
I3: If a file of the same name exists, Replace, Save with a new name and Cancel are offered
A1: The reasons are a list whose count is announced when the dialog opens
A2: Enter never triggers Cut for real
