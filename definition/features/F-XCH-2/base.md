---
id: F-XCH-2
title: 3MF with colours and plates
status: active
version: 0.2.0
rev: 0
page: FEAT.XCH
slot: features
order: 2
source: [SRC-15#p7, SRC-15#p18, SRC-15#p19, SRC-15#p52, SRC-15#p59, SRC-24#p24, SRC-19#p24]
requires: [F-XCH-1]
hash: 40ddca2b489e
pins: [definition@0.11.1]
---

G1: A multicolour print opens in the member's slicer with its colours and plates already set.
C1: One 3MF file carries the bodies, their colours and filament slots, and where each sits on the plates (EX-3, P3-1). Must.
C2: The file works with PrusaSlicer and Bambu Studio (EX-3). Must.
C3: The finished file can be opened in the member's slicer in the same action (EX-3). Should.
AC1: The flying toaster exports as one file that opens in Bambu Studio with both plates and all four filament slots assigned (SRC-24#p24, step 23) (UC-1).
AC2: The handheld opens in PrusaSlicer or Bambu Studio with its bodies, plate layout and colours together (SRC-19#p24, step 21) (UC-1).
AC3: An embossed word with its own colour prints in that colour without being a separate part (SRC-24#p22, step 21) (UC-1).
AC4: If no slicer is found, the file is still saved and the member is told where it is (UC-1).
<!-- file: prose.md -->
**Problem.** With an STL, colours and plate layouts have to be set again by hand in the slicer every time the part changes.

**Change.** A 3MF file carries everything together: the bodies, the colour and filament slot of each body or face, and the position of each body on its plate. It works with PrusaSlicer and Bambu Studio, the slicers members already use. Exporting can open the file in the chosen slicer straight away. If that slicer is not found, the file is still saved and the member is told where.

**Done when.** The flying toaster opens in Bambu Studio with two plates and four slots assigned; the handheld opens in either slicer with bodies, layout and colours in place; and an embossed word keeps its own colour without being a separate part.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Send a multicolour print to the slicer
---

**Actor:** Member with a multi-filament printer. **Precondition:** Bodies have filament slots and are laid out on plates.

**Goal:** Slice without setting anything again.

**Outcome:** The slicer shows the same bodies, colours, slots and plates as HackCAD.
