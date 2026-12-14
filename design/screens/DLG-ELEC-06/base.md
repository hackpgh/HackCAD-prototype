---
id: DLG-ELEC-06
title: Mounting plate
status: active
version: 0.1.0
rev: 0
area: ELEC
source: [SRC-27#p19, SRC-24#p20, SRC-18#p30]
serves: [F-ELEC-9]
satisfies: [F-ELEC-9.AC1, F-ELEC-9.AC2, F-ELEC-9.AC3]
maturity: draft
hash: 10183a157c52
pins: [definition@0.2.0]
---

E1: Modules | the modules selected or on the surface | a list with their hole counts
E2: Plate | size and thickness | "Fit to modules" by default, 3 mm thick
E3: Standoffs | "Heat-set insert", "Screw into plastic", and height | "16 standoffs · M2.5 heat-set inserts"
E4: Spacing | smallest distance between modules | 2 mm
E5: Preview | plate, standoffs and modules | modules that were moved show a ghost at the old place
E6: Insert as | "Part", "Part + standoffs", "Reference" | shown instead of E1 to E4 when a single module is dropped on a body
S1: state no modules: → OK is disabled, and the hint bar reads "Drag modules from the Electronics shelf first."
S2: state module without holes: → its row reads "No holes: corner supports"
S3: state typed plate too small: → "The modules need at least 74 × 66 mm."
I1: entry: Mounting plate in the Electronics tools, or a module dropped on a face
I2: exit: OK adds "Mounting plate" with the print chip; the standoffs follow when a module is moved
A1: modules can be moved with the arrow keys in 1 mm steps
<!-- file: prose.md -->
This dialog gathers ready-made modules on a printed plate with a standoff under every mounting hole. The same standoffs can be added to a body when one module is dropped onto it.
