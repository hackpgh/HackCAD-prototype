---
id: M-BODY-1
title: Body
status: active
version: 0.2.0
rev: 0
page: ARCH.2
slot: entities
order: 3
level: entity
realizes: [F-PRT-2, F-VIEW-6, F-FEAT-6]
hash: e1bde3ce945e
---

F1: id: string · key — given by the feature that first made the body
F2: name: string — for example Back shell
F3: colour: string · optional — sRGB hex value
F4: filamentSlot: int · optional — slot on the printer, starting at 1
F5: faceColours: map · optional — persistent face name to colour and slot
F6: appearance: string · optional — display material such as walnut, brushed aluminium or translucent white
F7: visible: bool — shown in the viewport
I1: The shape of a body MUST NOT be stored in document.json
I2: A filament slot MUST be between 1 and the number of slots of the chosen printer, or be reported
<!-- file: prose.md -->
One solid piece of a part. The document stores only what the user decided about it (name, colour, filament slot, material); its shape is computed. Colour and slot go into 3MF files and material into the BOM (SRC-15#p46).
