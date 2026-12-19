---
id: DLG-SHELL-01
title: Project type and tool sets
status: active
version: 0.4.7
rev: 2
maturity: draft
area: SHELL
serves: [F-TYPE-1]
satisfies: [F-TYPE-1.AC3, F-TYPE-1.AC5]
over: SCR-SHELL-02
source: [SRC-15#p4, SRC-18#p29, SRC-16#p4, SRC-15#p21]
hash: e8ba4a938a49
pins: [definition@0.8.1, design@0.13.4]
---

E1: "Project type" cards | the type profiles | the current type is selected
E2: "Tool sets" switches | the project | one per set with a line on what it adds, such as "Motion: linkages, drives, motion studies"
E3: Line "Your model and units stay as they are" | — | always shown
E4: "Apply" and "Cancel" buttons | — | —
S1: state set turned off: a tool set that the project has is turned off, whether or not anything was made with it → "Its tools will be hidden; what you made with them stays"
S2: state type needs no set: a set the type includes is on and cannot be turned off → its switch is locked with "Part of ‹type›"
I1: entry: Project ▸ Tool sets, Project ▸ Project type, or "Tool sets…" on the type chip
I2: "Apply" changes the toolbar, shelves and tabs at once; it can be undone
A1: Esc cancels; Enter applies; focus starts on the current type
