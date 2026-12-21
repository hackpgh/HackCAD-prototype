---
id: R-ELEC-002
title: Circuit export for HackBench
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 2
source: [F-ELEC-3.AC13, F-ELEC-3.C12, SRC-28#p18, SRC-29#p7]
requires: [R-ELEC-001]
constrained_by: [A-ELEC-1, A-XCH-1]
design: [SCR-ELEC-01.E15]
hash: 64f10bdf1eea
pins: [specification@0.20.9]
---

C1: A-XCH-1 MUST export the project's circuit as UTF-8 JSON with the keys `format` ("hackcad-circuit"), `version` (1), `parts`, `nets` and `layouts`.
C2: A-XCH-1 MUST write each part with its designator, library ID, value, pins and ratings, and each net with its ID, name, role and pin references such as "U1.D9".
C3: A-XCH-1 MUST write each proto-board layout with its type, columns, rows, placements (part, hole per pin, rotation), wires (end holes, bends, style, colour, net), bridges and cuts.
C4: A-XCH-1 MUST write an unknown rating as `null` and never leave its key out.
C5: A-XCH-1 MUST produce byte-identical output for an unchanged circuit, with keys and lists in a fixed order.
C6: A-XCH-1 MUST refuse the export with the error `nothing_to_export` when the netlist has no parts, and write no file.
V1: The night-light export contains 6 parts, 6 nets and one half-breadboard layout, and is the same on every platform.
