---
id: M-DOC-1
title: Document
status: active
version: 0.2.0
rev: 0
page: ARCH.2
slot: entities
order: 1
level: entity
realizes: [F-APP-1, F-TYPE-1, F-TYPE-3]
hash: 9b4a0a986757
---

F1: id: string · key — stable for the life of the project
F2: formatVersion: int — version of the file format; older files are migrated on open
F3: appVersion: string — HackCAD version that last saved the file
F4: name: string — shown on the start screen and in title blocks
F5: projectType: enum — woodworking, print3d, electronics or machining
F6: toolSets: list<enum> · optional — extra groups turned on: motion, electronics, cnc, print3d, casting
F7: units: enum — mm or in, the default for typing and display
F8: properties: map · optional — author, material note, revision and other title-block fields
F9: printerProfile: string · optional — the printer whose values fill the printer scope
F10: linkedFiles: list<LinkedFile> · optional — path, format (kicad_pcb or step), content hash and mapped IDs of each linked file
R1: parameters: → M-PRM-1 (0..*) — project-scope named values
R2: parameterSets: → M-PRM-2 (0..*) — copied sets and variant tables
R3: parts: → M-PART-1 (0..*) — every part made in the project
R4: instances: → M-ASM-1 (0..*) — placed parts and sub-assemblies
R5: joints: → M-ASM-2 (0..*) — how instances are held together
R6: motion: → M-MOT-1 (0..*) — links, drives and studies
R7: drawings: → M-DRW-1 (0..*) — sheets
R8: jobs: → M-CAM-2 (0..*) — machining jobs
R9: librarySnapshots: → M-LIB-1 (0..*) — copies of the templates used, so the file opens offline
R10: netlist: → M-ELEC-1 (0..*) — the electronic parts and nets of the one project netlist
R11: boards: → M-ELEC-2 (0..*) — boards, breadboards and other layouts of that netlist
I1: Changing the project type MUST NOT change parts, features or parameters
I2: IDs MUST be unique in the document and MUST NOT be reused
I3: Fields unknown to the running version MUST be kept and saved back
<!-- file: prose.md -->
One project, stored as one `.hackcad` file. It holds intent only: parameters, parts with their feature lists, assemblies, drawings, jobs and electronics. Shapes are rebuilt from it and are not part of it (SRC-15#p46). The project type is a starting point and can be changed later without changing the model.
