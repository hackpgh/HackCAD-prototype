---
id: R-ELEC-001
title: Project netlist
status: active
version: 0.20.16
rev: 1
page: REQ.ELEC
slot: reqs
order: 1
source: [F-ELEC-3.C1, F-ELEC-3.AC1, F-ELEC-3.AC8, SRC-15#p45, SRC-15#p47]
constrained_by: [A-ELEC-1, A-DOC-1, A-LIB-1]
design: [SCR-ELEC-01.E8, SCR-ELEC-01.S2, SCR-ELEC-01.S5]
hash: 83b23d710ff1
pins: [specification@0.20.9]
refs: [A-DOC-1, A-ELEC-1]
---

C1: A-ELEC-1 MUST keep at most one netlist per project, created empty with the first board or layout, or with the first part when no layout comes before it, and shared by every board, proto-board and schematic layout of that project.
C2: A-ELEC-1 MUST store for each part its designator, library part, value, pins (number, name, role) and the ratings of its library part (logic voltage, maximum pin current, forward voltage, forward current, inductive, polarity, voltage rating), with an unknown rating stored as null.
C3: A-ELEC-1 MUST store each net with a permanent ID, a name, a role (supply, ground or signal) and its set of pins, and a pin belongs to at most one net.
C4: A-ELEC-1 MUST number a new part with its library prefix and the lowest free number, so that the first resistor is R1 and the first photoresistor is LDR1.
C5: A-ELEC-1 MUST count the connections of a net with n pins as n − 1, or 0 for an empty net, and the project total as the sum over its nets.
C6: A-ELEC-1 MUST merge two nets when a connection joins them and at most one of them has a given name, keeping the given name and the older net's ID.
C7: A-ELEC-1 MUST refuse a connection between two nets that both have given names with the error `net_name_conflict` carrying both names, and leave the netlist unchanged, unless the command says which name to keep.
C8: A-DOC-1 MUST record every netlist change as one command that can be undone, whichever view, pin map or pasted list it came from.
C9: A-ELEC-1 MUST remove a deleted part's pins from their nets and keep a net with a given name even when it has no pins left.
V1: The night-light circuit loads as 6 parts, 6 nets and 10 connections; joining 5V to GND is refused and leaves them unchanged.
