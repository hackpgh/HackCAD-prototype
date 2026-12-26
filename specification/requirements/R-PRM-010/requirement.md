---
id: R-PRM-010
title: Printer, material and library values
status: active
version: pending
rev: 2
page: REQ.PRM
slot: reqs
order: 10
source: [F-PRM-2.C3, F-PRM-2.C4, F-PRM-2.AC2, F-PRM-2.AC3]
constrained_by: [A-PRM-1, A-PROF-1, A-UI-1]
requires: [R-PRM-009]
design: [SCR-PARAM-01.E6, SCR-PARAM-01.S3]
hash: 0c6dc18ed711
pins: [specification@0.21.1]
refs: [A-DOC-1, A-PRM-1, A-PROF-1, A-UI-1]
---

C1: A-PRM-1 MUST provide the values of the active printer profile under the prefix printer., such as printer.slip, printer.press, printer.run, printer.clear and printer.nozzle.
C2: A-PRM-1 MUST provide the values of a part's stock or filament under the prefix stock., such as stock.thickness, as the part that uses them sees them.
C3: A-PRM-1 MUST refuse to change a printer or material value from the project, and say where it can be changed.
C4: A-PRM-1 MUST evaluate what depends on them again when the profile, the stock or the chosen printer or stock changes.
C5: A-PRM-1 MUST provide the exposed settings of a library part under the part's name, such as rail.length, and accept a project formula as the setting.
C6: A-PRM-1 MUST report the error "No printer is chosen", or "This part has no stock", for a formula that uses a value which is not there, and keep the last value.
C7: A-UI-1 MUST show these rows with a lock, and link "From ‹profile or stock›" to the place where the value can be changed.
C8: A-PROF-1 MUST supply the profile values as data, so that a test profile can stand in for a real one.
C9: A-DOC-1 MUST keep a copy of the values of the chosen printer, and of the stock of each part, in the project.
C10: A-PRM-1 MUST write a part's new name into the formulas that use its settings when the part is renamed.
C11: A-PRM-1 MUST refuse an exposed setting that a formula could not name, because the part's name has a space or such, or another part of the same name has that setting.
C12: A-PRM-1 MUST refuse to delete a part when a formula outside it uses one of its settings, and name the formula.
V1: A formula with printer.slip and one with stock.thickness are read while the printer and the stock are changed.
