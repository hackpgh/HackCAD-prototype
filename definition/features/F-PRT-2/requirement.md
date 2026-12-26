---
id: F-PRT-2
title: Colour and filament slot per body and face
status: active
version: 0.12.1
rev: 1
page: FEAT.PRT
slot: features
order: 2
source: [SRC-15#p7, SRC-15#p19, SRC-15#p29, SRC-19#p23, SRC-24#p22, SRC-24#p23]
requires: [F-FEAT-1]
hash: 16ad07a1f224
pins: [definition@0.8.0]
refs: [F-VIEW-6, F-XCH-2, UC-1]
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
AC4: The filament list shows for each slot in use whole grams, such as "about 34 g", estimated from 1.2 mm walls, 15 % infill and the density of the material, times the quantity; the numbers change when a body changes slot (SRC-24#p22, step 21) (UC-1).
AC5: Every body carries its slot into the print file, with nothing to set again in the slicer (UC-1) (SRC-19#p23, step 20).
N1: Writing the file belongs to F-XCH-2; preview materials such as wood or glow belong to F-VIEW-6.
