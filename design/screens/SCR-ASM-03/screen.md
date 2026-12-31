---
id: SCR-ASM-03
title: Bill of materials
status: active
version: pending
rev: 4
maturity: draft
area: ASM
kind: Preview
serves: [F-ASM-3]
satisfies: [F-ASM-3.AC3, F-ASM-3.AC4]
hash: b9fd3aa2ef96
pins: [definition@0.12.4]
---

E1: Groups | processes | Print, Cut, Laser, CNC, Cast and Buy, each with its word and a chip; empty groups are left out
E2: Rows | parts and library data | "Qty", "Name", size or cut length, "Material" and, where a part has one, the supplier part; equal parts are added through all sub-assemblies
E3: Cut list | stock parts | "Cut list" beside the Cut group: stock, length in project units and pieces
E4: Cables and belts | belts of the library, wires, cables and cable chains of the wiring list | "Cables and belts" with the length to buy and the spare that is included; wires are one line for each colour, such as "Red wire" with how many, and "Not known" when none of them has a length; a cable and a cable chain are a line each, by name
E5: Print, PDF, CSV | - | "Print", "PDF" and "CSV", and at the left "Letter" or "A4"; at the top right is on how many pages it prints
S2: state empty: no parts to make or buy → "Reference parts are never listed. Add a part to make or buy."; Print, PDF and CSV are off
S3: state left out: a drawn part is not placed while others are, or a part has no shape now → a line below the lists, on paper too: "Not counted, as it is not placed in the assembly: Knob"
S5: state wires: some wires have no length, or a part with wires is placed more than once → a line below the lists, on paper too: "Wires without a length, as a pin is not in the model: 2" and "Placed more than once, with wires counted for one: Lamp"
S4: state late: the project changed → the old list stays until the new one is there, and Print, PDF and CSV are off until then
I1: entry: Print BOM in the toolbar of Assembly; the list follows the project while it is open
A1: A real table with headings, so that a screen reader can move by column
