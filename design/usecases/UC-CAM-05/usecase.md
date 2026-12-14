---
id: UC-CAM-05
title: Post a job and try it in air
status: active
version: 0.1.0
rev: 0
maturity: draft
area: CAM
persona: [all]
serves: [F-CAM-5]
realizes: [F-CAM-5.UC-1, F-CAM-5.UC-2, F-CAM-5.UC-3]
satisfies: [F-CAM-5.AC1, F-CAM-5.AC2, F-CAM-5.AC3, F-CAM-5.AC4, F-CAM-5.AC5, F-CAM-5.AC6, F-CAM-5.AC7]
screens: [SCR-CAM-03, DLG-CAM-03, SCR-CAM-04]
flow: FL-CAM-01
source: [SRC-20#p24, SRC-20#p25, SRC-29#p9, SRC-31]
hash: 14af86365b54
pins: [definition@0.3.0, design@0.4.8]
---

G1: Get files that are safe to take to the machine, and try them in air first.
P1: The job has been simulated.
T1: The member clicks Post G-code.
S1: The Post dialog (DLG-CAM-03) lists the files, what each starts with, and Dry run, which is on for a first job.
S2: The member clicks Save files; all files of the post are written to the chosen folder.
S3: The member prints the setup sheet (SCR-CAM-04) and takes both to the machine.
S4: With another member present, the member runs the dry-run files and watches the motion above the blank.
S5: Back in HackCAD the member ticks The dry run went well, then posts again with Dry run off.
X1: S1 — something blocks posting → no file is written; every reason is listed, and each opens the place to fix it.
X2: S1 — the member turns Dry run off on a first job → HackCAD asks for confirmation, with Keep dry run as the default button.
X3: S2 — a file cannot be written → none of the files are left in the folder, and the dialog names the folder and the cause.
X4: S4 — something moved the wrong way → the member does not tick the box; the machine profile is opened for a new air-cut test.
O1: The project records which files were posted, for which machine, and whether they were dry-run files.
K1: A person decides that the dry run went well; HackCAD never assumes it.
