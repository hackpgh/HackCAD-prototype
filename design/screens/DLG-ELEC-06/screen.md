---
id: DLG-ELEC-06
title: Mounting plate
status: active
version: pending
rev: 2
area: ELEC
source: [SRC-27#p19, SRC-24#p20, SRC-18#p30]
serves: [F-ELEC-9]
satisfies: [F-ELEC-9.AC1, F-ELEC-9.AC2, F-ELEC-9.AC3]
maturity: draft
hash: 330cc9b9f798
pins: [definition@0.12.4]
---

E1: Modules | the modules on the surface that stand on nothing else yet, all ticked | a list with their hole counts; a module without a tick is left off the plate
E2: Plate | size and thickness | "Fit to modules" by default, or "Type the size" with a length and a width; 3 mm thick
E3: Standoffs | "Heat-set insert", "Screw into plastic", and height, 5 mm to start | the number of standoffs with the thread, such as "16 standoffs · M2.5 heat-set inserts"
E4: Spacing | smallest distance between modules | 2 mm
E5: Preview | plate, standoffs and modules | modules that were moved show a ghost at the old place, with a line to the new one
E6: Insert as | "Part", "Part + standoffs", "Reference" | in the insert panel of the library, not here, when a module is dropped on a flat face of a body
S1: state no modules: → OK is disabled, and the panel and the hint bar read "Drag modules from the Electronics shelf first."
S2: state module without holes: → its row reads "No holes: corner supports"
S3: state typed plate too small: → "The modules need at least 74 × 66 mm.", with the size in the units of the project; OK is disabled
I1: entry: Mounting plate in the Electronics tools, or a module dropped on a face
I2: exit: OK adds "Mounting plate" with the print chip; the standoffs follow when a module is moved. Modules that are moved too close afterwards are pushed apart the next time the plate is edited
A1: the module that is chosen in the list or the view can be moved with the arrow keys in 1 mm steps
