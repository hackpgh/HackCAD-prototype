---
id: SCR-WOOD-09
title: Process chips
status: active
version: pending
rev: 7
maturity: draft
area: WOOD
serves: [F-FAB-1]
satisfies: [F-FAB-1.AC1, F-FAB-1.AC2, F-FAB-1.AC3, F-FAB-1.AC4, F-FAB-1.AC5]
source: [SRC-18#p29, SRC-23#p17, SRC-15#p29]
hash: c56b106b6e3e
pins: [definition@0.12.4]
---

E1: Chip | every body in the model tree, in a column at the right of the names; also in the properties of a selected body | icon and word: "print" blue, "cut" amber, "laser" red, "CNC" orange, "cast" slate, "bought" pink, "ref" grey
E2: Chip menu | — | the seven processes, each with its icon, one line and at the right the word of its chip: "Reference only: checked, never made"; the one that the body has is marked; "Process" in the context menu of a body opens the same menu
E3: Process filter | top of the model tree | "All" and the processes in use; it is there once the project has a body
E4: By process | export window, a window of its own | one row per process with its bodies and its files: "Cut · ‹n› parts · cut-list.csv, plans.pdf", "Laser · 1 part · ‹stock›.dxf", "3D print · ‹n› parts · ‹project›.3mf"; a project with a circuit or a board also has "Electronics · 1 list · wiring-list.csv"; the names of the bodies stand under the title; ‹n› counts each part as often as it is placed
E5: Folder | — | "Save to" with the folder the member exported to last, else the folder of the project, and "Browse…"
S1: state ref: → the body is drawn grey and see-through, and its chip has a lock icon; a reference from the library or a file has the lock before its name too
S2: state filtered: → the tree shows a line "Showing print only · Show all", the bodies of that process and their parts, without sketches and steps; a filter whose last body goes returns to "All"
S3: state nothing to write: a group has no file format yet or no parts ready → its row is grey with the reason below it: "Nothing to write yet: HackCAD cannot make this file yet."; the other rows can be exported
S4: state fixed: the body is a reference or a footprint from the library or a file → the menu opens with every process greyed and a line at the top, "This is a reference: it is looked at, not made" or "This is a footprint: only its cuts are made"; Insert as changes it
S5: state folder is there: → "There is a folder ‹name› already. Replace the files in it that have the same names? Its other files stay." with "Keep" and "Replace"; nothing is written before the answer
S6: state working: → "Writing the files…"; "Cancel" stops it until the first file is written, then "Stopped; no file was written"
S7: state done: → "‹n› files written into ‹folder›" with "Show in folder", and "Left out: ‹groups›" when some were; "Cancel" becomes "Close"
S8: state nothing made: every body is ref or bought → "Nothing here is made: every body is a reference or is bought. Click the chip of a body in the model tree to change that."; "Export all" is disabled
S9: state new body: → its chip starts with the process of the project type: cut for Woodworking, print for 3D print and Electronics, CNC for Machining; a library part inserted as a part has that of its library entry, and a split, pattern or mirrored body that of the body it came from
S10: state not placed: drawn parts are not placed in Assembly while others are → their row names them after the others, "Not placed in Assembly: ‹names›"
I1: click a chip → the menu; choosing a process is one undoable step
I2: several bodies selected → the change applies to all of them, but for references and footprints among them, which keep theirs; the chip of a body that is not selected changes that body alone
I3: File ▸ "Export by process…" ▸ "Export all" → writes a folder per process; the command search finds it too
I4: click a row of the export window → its bodies are selected, so that the view and the tree show them
A1: chips are never colour alone; they are announced as "Process: laser"; Tab reaches a chip and Space or Enter opens its menu; a change of the filter is announced
