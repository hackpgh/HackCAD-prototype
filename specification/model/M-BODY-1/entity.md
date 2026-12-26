---
id: M-BODY-1
title: Body
status: active
version: pending
rev: 2
page: ARCH.2
slot: entities
order: 3
level: entity
realizes: [F-PRT-2, F-VIEW-6, F-FEAT-6]
hash: b5f8e7c8c369
refs: [R-FAB-001]
---

F1: id: string · key — given by the feature that first made the body
F2: name: string — for example Back shell
F3: colour: string · optional — sRGB hex value
F4: filamentSlot: int · optional — slot on the printer, starting at 1; kept with the project's print settings, not with the shape
F5: faceSlots: list · optional — persistent face names with their slot, kept as F4
F6: appearance: string · optional — display material such as walnut, brushed aluminium or translucent white
F7: visible: bool — shown in the viewport
F8: quantity: int · optional — copies to print, 1 when absent
F9: process: string · optional — how the body is made, when the member chose it at the chip of the body or a change of the project type kept it; absent when it is the one the body starts with (R-FAB-001)
F10: down: direction · optional — the side chosen to lie on the bed
I1: The shape of a body MUST NOT be stored in document.json
I2: A filament slot MUST be between 1 and the number of slots of the chosen printer, or be reported
