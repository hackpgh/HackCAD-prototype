---
id: M-DRW-1
title: Drawing sheet
status: active
version: 0.21.4
rev: 3
page: ARCH.2
slot: entities
order: 12
level: entity
realizes: [F-DRW-1, F-DRW-2, F-DRW-3, F-DRW-4]
hash: c5ba724a636f
refs: [M-ASM-1, M-PART-1]
---

F1: id: string · key — for example sheet-1
F2: size: enum — A4, A3, Letter or Tabloid
F3: projection: enum — first or third angle
F4: template: enum — plain, shop, woodworking or casting
F5: views: list<View> — kind (front, top, right, bottom, iso, section-A, detail-B), position, own scale, whether hidden lines, smooth edges and reference bodies are drawn, whether it was dragged out of line, and of a section or a detail where it is taken
F6: dimensions: list<Dimension> — each in one view, with anchors on persistent names of edges and corners, the model dimensions it came from, its turn, where its label stands, the value it measured last, and the tolerance it was given when it exists only on the sheet
F7: name: string — such as Sheet 1
F8: portrait: bool — otherwise the sheet is landscape
F9: scale: number — paper per model, as the title block gives it
F10: holeTables: list<HoleTable> — at most one per view: its place, the point picked as 0,0 and the tags given to holes, also to ones that are gone
F11: cells: map · optional — the title-block cells the member typed
F12: drawnBy: string — the member who made the sheet
F13: changed: date — the day the sheet was last changed
F14: depthHintOff: bool · optional — the hint about hidden depths was closed on this sheet
F15: parts: list<PartID> — what the views show; a deleted part stays named
F16: frames: list<map> · optional — the geometric tolerances: characteristic, value in mm, the face by persistent name, the letters of its datums in order, the view and the place of the frame on the paper
R1: parts: → M-PART-1 (0..*) — what the views show
R2: instances: → M-ASM-1 (0..*) — assemblies the views show
I1: A dimension MUST measure the model, and its value MUST NOT be typed over
I2: An annotation whose reference is lost MUST stay on the sheet, marked
