---
id: F-PRT-2
title: Colour and filament slot per body and face
status: active
version: 0.2.0
rev: 0
page: FEAT.PRT
slot: features
order: 2
source: [SRC-15#p7, SRC-15#p19, SRC-15#p29, SRC-19#p23, SRC-24#p22, SRC-24#p23]
requires: [F-FEAT-1]
hash: 5716d12fa5cc
pins: [definition@0.8.0]
---

G1: Multicolour printing today means assigning colours again in the slicer every time the model changes; colour should be part of the design.
C1: Must: every body has a colour and a filament slot (P3-1).
C2: Must: a single face can have another slot than its body, so raised text prints in its own colour without being a separate part (P3-1).
C3: Must: the member says which material and colour is loaded in each slot of the printer.
C4: Could: a body's colour can be picked from swatches in the same place as its other actions, without dragging (UF-78).
C5: Should: the member sees about how many grams of each filament the project needs.
AC1: With four slots set to Silver PLA, White PLA, Black PLA and Natural PETG, a member gives each body a slot and the model is shown in those colours (UC-1) (SRC-24#p22, step 21).
AC2: The raised word TOAST on a silver body is given the black slot, and stays one body (UC-1) (SRC-24#p22, step 21).
AC3: Slots stay on their bodies and faces after the model is edited and rebuilt, saved and opened again (UC-1).
AC4: The filament list shows grams for each slot in use, and the numbers change when a body changes slot (UC-1) (SRC-24#p22, step 21).
AC5: Every body carries its slot into the print file, with nothing to set again in the slicer (UC-1) (SRC-19#p23, step 20).
N1: Writing the file belongs to F-XCH-2; preview materials such as wood or glow belong to F-VIEW-6.
<!-- file: prose.md -->
**Problem.** A multicolour printer can print up to four filaments at once, but the colours usually live in the slicer project, away from the design. Change the model, and the colouring has to be done again.

**Change.** Colour becomes part of the model. Each body has a filament slot; a face can have its own, so embossed text can be black on a silver body without being a separate part. The member lists what is loaded in the printer's slots, colours bodies by dragging a filament on them or picking a swatch, and sees roughly how many grams of each filament the project needs.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Colour a multicolour print
---

**Actor:** a member with a multi-slot printer. **Precondition:** the parts are modelled and a printer is chosen.

**Goal:** decide which part, and which detail, prints in which filament.

**Outcome:** every body and chosen face has a slot; the choice is stored with the model and reaches the slicer unchanged.
