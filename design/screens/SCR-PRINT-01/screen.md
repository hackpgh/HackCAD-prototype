---
id: SCR-PRINT-01
title: Print tab
status: active
version: pending
rev: 4
maturity: draft
area: PRINT
serves: [F-PRT-1 (E1 E6 S2), F-PRT-2 (E2 E3 I2 I3), F-PRT-3]
satisfies: [F-PRT-1.AC3, F-PRT-2.AC1, F-PRT-2.AC2, F-PRT-2.AC4, F-PRT-3.AC1, F-PRT-3.AC2, F-PRT-3.AC3, F-PRT-3.AC4]
source: [SRC-24#p22, SRC-24#p23, SRC-25#p16, SRC-27#p23, SRC-19#p23]
hash: e0ac0848d5fb
pins: [definition@0.12.4]
refs: [DLG-PRINT-01]
---

E1: Printer chip | the project's printer | name and bed size; click opens DLG-PRINT-01
E2: Filaments list | one row per slot of the printer | slot number, material, colour swatch, "about 34 g"; the material and colour are chosen in the row
E3: Bodies list | bodies with the print process | name, swatch, quantity, and "fits" or "too big"; the quantity is as often as the part is placed until the member chooses one
E4: Toolbar | — | "Orient", "Supports", "Pack" with the choices "Auto" and "Pack variants", "Export 3MF"
E5: Plate view | the packed plates | the bed to scale with its bodies in print colours; one thumbnail per plate with its material, "Plate 1 · PETG"
E6: Bed check line | the last check | in the status bar: "fits the Prusa MK4 (250 × 210)" in green with a check mark, or "Baseplate is 44 mm too wide" in red with a warning triangle
S1: state empty: no body has the print process → "Nothing to print yet · Mark a body as print in the model tree" with a button that goes to Model
S2: state too big: a body exceeds the build volume → red outline on the body; the panel offers "Split for printing" and "Orient"
S3: state overhangs shown: after Supports → faces over 45° are red and hatched; the panel says "Supports needed: 2 areas" or "Supports: none needed"
S4: state out of date: the model changed after packing → plates are dimmed with "The model changed · Pack again"
S5: state one slot: the printer has one slot and bodies use several colours → amber "This printer prints one colour at a time. Bodies are grouped by colour on separate plates."
S6: state parts placed: the project has placed parts → a line below the quantity of the body says "As placed in Assembly: ‹n›", "Assembly needs ‹n›" when the member chose another number, or "Not counted in Assembly" for a part that is not placed
I1: entry: the Print tab, or Ctrl/Cmd and its number
I2: drag a filament's swatch from E2 onto a body → colours it, with Shift held onto a face → colours that face; the target is outlined while dragging
I3: right-click a body in E3 or in the view → its menu shows the slots as swatches with their number and material, "3 · PLA"
I4: "Pack" ▸ "Auto" → orients bodies that have no chosen orientation, then fills plates; Undo restores the previous plates
I5: drag a body on a plate → moves it; it cannot be dropped overlapping another or outside the bed
A1: every colour is paired with its slot number and name; red overhangs are also hatched
A2: E3 is a list that can be operated with the keyboard: arrows move, 1 to 9 assign a slot
