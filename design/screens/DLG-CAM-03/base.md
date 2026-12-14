---
id: DLG-CAM-03
title: Post G-code
status: active
version: 0.1.0
rev: 0
maturity: draft
area: CAM
kind: Dialog
serves: [F-CAM-5]
satisfies: [F-CAM-5.AC1, F-CAM-5.AC2, F-CAM-5.AC3, F-CAM-5.AC4, F-CAM-5.AC5]
hash: c189cb4de821
pins: [definition@0.2.0]
---

E1: Machine and method | profile | "Shapeoko 3 XL · one file per setup, with a pause for each bit"
E2: File list | job and profile | Names in running order with the setup, bits and run time
E3: Summary preview | each file's header | Stock, zero, units, tools and flip for the selected file
E4: Dry run | member and machine | Switch with "Runs the whole job in air, spindle off, 10 mm or more above the blank." On for a first job, with "On because this is your first job on this machine"
E5: Reasons list | posting checks | Replaces E2 and E3 when posting is blocked; each line says what is wrong and has a button that opens the place to fix it
E6: Folder | space setting | The space's CNC folder by default, with Change
E7: Save files | - | Writes all the files, or none
E8: The dry run went well | member | Check box shown after dry-run files were saved for this machine
S1: state blocked: at least one reason → "This job cannot be posted yet" with E5; Save files is absent, not just greyed
S2: state machine not ready: values are missing → "The Genmitsu's bit-change commands have not been set up" or "Travel Z is missing", with Finish setup
S3: state ready: no reasons → files listed and Save files available
S4: state saved: files written → names and folder, with Open folder and Print setup sheet
S5: state write error: the folder cannot be written → "Nothing was saved" with the cause and Change folder
S6: state older files: the job changed after posting → "The files from 14 Dec, 10:32 no longer match this job"
I1: entry: Post G-code in the toolbar or in SCR-CAM-03; it can always be opened, so that the reasons can be read
I2: Turning Dry run off before E8 is ticked asks "Cut for real on your first run?" with Keep dry run as the default and Cut for real as the other button
I3: If a file of the same name exists, Replace, Save with a new name and Cancel are offered
A1: The reasons are a list whose count is announced when the dialog opens
A2: Enter never triggers Cut for real
<!-- file: prose.md -->
The last step before a machine. The dialog shows either what will be written or every reason why nothing can be.
