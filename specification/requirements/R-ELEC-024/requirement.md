---
id: R-ELEC-024
title: Mounting plate for several modules
status: active
version: pending
rev: 1
page: REQ.ELEC
slot: reqs
order: 24
source: [F-ELEC-9.C3, F-ELEC-9.AC1, F-ELEC-9.AC2, SRC-27#p19]
requires: [R-ELEC-023]
constrained_by: [A-EVAL-1, A-ELEC-1, A-UI-1]
design: [DLG-ELEC-06.E1, DLG-ELEC-06.E2, DLG-ELEC-06.E3, DLG-ELEC-06.E4, DLG-ELEC-06.E5, DLG-ELEC-06.S1, DLG-ELEC-06.S3, DLG-ELEC-06.I1, DLG-ELEC-06.I2, DLG-ELEC-06.A1]
hash: d875c080a7dc
pins: [specification@0.21.4]
refs: [A-ELEC-1, A-EVAL-1]
---

C1: A-EVAL-1 MUST build from two or more selected modules, or one, a plate with one standoff centred under each mounting hole, with the module's hole size and the chosen fixing (heat-set insert or screw into plastic).
C2: A-ELEC-1 MUST move modules that are closer than the spacing (2 mm to start) apart along the axis of the smaller overlap until every pair is at least that far apart, moving each as little as possible and keeping their order.
C3: A-EVAL-1 MUST size a plate set to Fit to modules as the outline of all modules plus 3 mm on each side, with a thickness of 3 mm and standoffs 5 mm high unless changed.
C4: A-ELEC-1 MUST refuse a typed plate that does not hold the modules, with the smallest size that does.
C5: A-EVAL-1 MUST keep the standoffs under the holes when a module is moved, and grow a Fit to modules plate with it; modules that are moved too close to each other afterwards MUST be moved apart when the plate is edited.
C6: A-EVAL-1 MUST give the plate the fabrication process print and describe it in the common form of a board, with the ports and warm parts of all its modules, so that Enclosure can take it (#122 builds Enclosure).
V1: Four modules with four holes each give one plate with 16 standoffs and at least 2 mm between every two modules.
