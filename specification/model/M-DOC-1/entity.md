---
id: M-DOC-1
title: Document
status: active
version: pending
rev: 10
page: ARCH.2
slot: entities
order: 1
level: entity
realizes: [F-APP-1, F-TYPE-1, F-TYPE-3]
hash: 52f5b585c63b
refs: [M-ASM-1, M-ASM-2, M-CAM-2, M-DRW-1, M-ELEC-1, M-ELEC-2, M-LIB-1, M-MOT-1, M-PART-1, M-PRM-1, M-PRM-2, M-STOCK-1, R-XCH-006]
---

F1: id: string · key — stable for the life of the project
F2: formatVersion: int — version of the file format, 2 in this HackCAD; older files are migrated on open and a newer one opens only after the member agrees
F3: appVersion: string — HackCAD version that last saved the file
F4: name: string · optional — what a project without a file is called, kept with its recovery data; once it has a file, the file name without its ending is the name everywhere
F5: projectType: string — woodworking, print3d, electronics, machining, or the ID of a type a space added
F6: toolSets: list<enum> · optional — extra groups turned on: motion, electronics, cnc, print3d, casting
F7: units: enum — mm, in_fractions or in_decimals, the default for typing and display
F8: properties: map · optional — author, material note, revision and other title-block fields
F9: printerProfile: string · optional — the printer whose values fill the printer scope; its ID and name with a copy of the values, so that the project opens alike elsewhere
F10: linkedFiles: list<LinkedFile> · optional — path, format (kicad_pcb or step), content hash and mapped IDs of each linked file; kept with the layout of the board it belongs to (M-ELEC-2.F11), not in a list of its own
F11: basedOn: string — the built-in type that projectType is based on, used when this computer does not know projectType
F12: namingVersion: int — the version of the rules by which faces and edges are named (`naming` in the manifest); stored names of an older rule are upgraded on open
F13: geometry: map<string, string> · optional — the shapes and meshes that came from files, each as text under the SHA-256 of its content and kept once however many steps use it; only those a step still names are saved, and a step that names one that is not there or cannot be read says so (R-XCH-006 C8)
F14: machine: map · optional — the machine that parts of a machining project are made on, with a copy of its values
F15: print: map · optional — the filament of each slot, per body its slot, face slots, quantity, process and orientation, and the packed plates
F16: stock: map · optional — the stock of the project, a copy with its ID, name and values (M-STOCK-1), from which new parts are made
F17: nextStock: map · optional — what the parts drawn next are made from instead of the stock of the project
F18: laidStock: map · optional — the sheet or board that lies at the origin and is no part
F19: buildOrder: list<id> · optional — the bodies in the order in which they are put together, once a member changed it; an ID of a deleted body is passed over
F20: cutList: map · optional — the waste in percent, the kerf in mm and whether the grain is kept, for the cut list, the order and the layout, once a member changed them
F21: planSet: map · optional — the paper of the printed plans, the order of their sheets and those left out, once a member changed them
F22: faceMarks: list<map> · optional — per face, by persistent name, its finish as Ra in micrometres when it is marked as machined and its datum letter when it is a datum
R1: parameters: → M-PRM-1 (0..*) — project-scope named values
R2: variants: → M-PRM-2 (0..1) — the table of variants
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
