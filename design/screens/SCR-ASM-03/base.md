---
id: SCR-ASM-03
title: Bill of materials
status: active
version: 0.1.0
rev: 0
maturity: draft
area: ASM
kind: Preview
serves: [F-ASM-3]
satisfies: [F-ASM-3.AC3, F-ASM-3.AC4]
hash: 4319d7eaddbf
pins: [definition@0.2.0]
---

E1: Groups | process chips | Print, Cut, Laser, CNC, Cast and Buy; empty groups are left out
E2: Rows | parts and library data | Quantity, name, size or cut length, material and supplier part
E3: Cut list | stock parts | Beside the Cut group, with lengths in project units
E4: Cables and belts | electronics and motion | Lengths to buy, including the spare
E5: Print, PDF, CSV | - | Letter or A4
S1: state undecided: parts without a process → "Not decided" first, with chips to set it
S2: state empty: no parts to make or buy → "Reference parts are never listed. Add a part to make or buy."
I1: entry: Print BOM in the toolbar
A1: A real table with headings, so that a screen reader can move by column
<!-- file: prose.md -->
One page to take to the shop.
