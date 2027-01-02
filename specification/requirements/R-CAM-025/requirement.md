---
id: R-CAM-025
title: Dialect templates and the file's summary
status: active
version: pending
rev: 4
page: REQ.CAM
slot: reqs
order: 25
source: [F-CAM-5.C1, F-CAM-5.C3, F-CAM-5.AC1]
constrained_by: [A-CAM-3, A-PROF-1]
design: [DLG-CAM-03.E3]
requires: [R-CAM-024]
hash: be358638841c
pins: [specification@0.21.4]
refs: [A-CAM-3, A-PROF-1]
---

C1: A-PROF-1 MUST read a template as data with these blocks: start, end, spindle start, spindle stop, bit change, probe, and the file's extension.
C2: A-PROF-1 MUST report a template with an unknown block or an unknown named place as invalid, with the line number.
C3: A-PROF-1 MUST allow only these named places: tool number, tool name, spindle speed, safe height, program name, units and wait time, and in the probe block alone probe depth and probe feed.
C4: A-PROF-1 MUST refuse a template whose start, end or spindle block moves X or Y, or in which any block changes units, or changes to incremental distance without changing back within the same block.
C5: A-PROF-1 MUST ship a generic RS-274 template that uses only G0, G1, G2, G3, G4, G17, G20, G21, G54, G90, G94, M0, M3, M5 and M2.
C6: A-PROF-1 MUST NOT use canned drilling cycles or M6 in it.
C7: A-CAM-3 MUST start every file with comments that give: the project and job, the setup and file number, the machine, that no air-cut test confirms the machine, as long as none does, the units, the stock's size, the zero in words, the flip sentence where there is one, each tool's number, name, drawer and speed, the dry-run state, the run time, the date and HackCAD's version.
C8: A-CAM-3 MUST turn project names, tool names and every other text from the member into plain ASCII without round brackets, semicolons, percent signs or line breaks before writing them into a comment.
C9: A-CAM-3 MUST keep every line at 70 characters or less.
C10: A-PROF-1 MUST refuse a template that holds !, ~ or ? anywhere, also in a comment.
C11: A-PROF-1 MUST refuse a template with a command that neither the maker of its controller names nor the profile lists as known.
C12: A-PROF-1 MUST refuse a block other than the bit change and the probe that moves the machine or its zero away from the job.
C13: A-CAM-3 MUST turn !, ~ and ? in every text from the member into plain characters before writing them into a comment.
C14: A-PROF-1 MUST refuse a command of which HackCAD does not know whether it starts the spindle, also when the profile lists it as known, and MUST refuse M3 and M4 outside the blocks that start the spindle.
V1: A machinist can tell from the first lines of a file which side, bits and zero it needs.
