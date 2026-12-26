---
id: DLG-PARAM-04
title: Batch export
status: active
version: 0.17.0
rev: 2
area: PARAM
serves: [F-PRM-3]
satisfies: [F-PRM-3.AC3, F-PRM-3.AC4]
source: [SRC-15#p29, SRC-18#p31, SRC-18#p40, SRC-25#p15]
maturity: draft
hash: 2890f0d4db16
pins: [definition@0.12.1, design@0.17.1]
refs: [SCR-PARAM-03]
---

E1: Format | 3MF or STL | remembers the last choice
E2: Parameter buttons | one per varied parameter, such as {units_x} | above the name field; a click inserts the name at the cursor
E3: Name field | a pattern such as bin-{units_x}x{units_y}x{units_h} | the extension is added by the format
E4: Include rows | one tick per other part, such as "Include baseplate", each with its own name field | off by default; the part's name is shown as the project writes it
E5: File list | the name each variant will get | updates while typing
E6: Folder | the last used folder | Browse opens the system dialog
E7: Export button | "Export 5 files" | counts the files
S1: state unknown name: → "There is no parameter called units_w" under the field; Export is disabled
S2: state same name twice: → both rows are red with "Screws and Bits would overwrite each other"; Export is disabled
S3: state files exist: → "2 of these files exist already", with Replace and Cancel
S4: state working: → a progress bar with the variant's name and "2 of 5", and Cancel; while the model is still being rebuilt, "Waiting for the model to be rebuilt…"
S5: state finished: → "5 files written", with Show in folder; failed variants are listed with their reason
I1: entry: File ▸ Batch export…, the search ("Batch export", also found as Variants, Design table or Sizes), or the Export ▸ Batch link in SCR-PARAM-03
I2: Cancel while working keeps the files already written and says which they are: "Stopped; these files are kept: …"; no file is left half-written
A1: the file list and the result are read out when they change
