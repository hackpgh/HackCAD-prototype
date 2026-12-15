---
id: R-PRM-010
title: Printer, material and library values
status: active
version: 0.2.0
rev: 0
page: REQ.PRM
slot: reqs
order: 10
source: [F-PRM-2.C3, F-PRM-2.C4, F-PRM-2.AC2, F-PRM-2.AC3]
constrained_by: [A-PRM-1, A-PROF-1, A-UI-1]
requires: [R-PRM-009]
design: [SCR-PARAM-01.E6, SCR-PARAM-01.S3]
hash: a04a0be87514
pins: [specification@0.5.0]
---

C1: A-PRM-1 MUST provide the values of the active printer profile under the prefix printer., such as printer.slip, printer.press, printer.run, printer.clear and printer.nozzle.
C2: A-PRM-1 MUST provide the values of a part's stock or filament under the prefix stock., such as stock.thickness, as the part that uses them sees them.
C3: A-PRM-1 MUST refuse to change a printer or material value from the project, and say where it can be changed.
C4: A-PRM-1 MUST evaluate what depends on them again when the profile, the stock or the chosen printer or stock changes.
C5: A-PRM-1 MUST provide the exposed settings of a library part under the part's name, such as rail.length, and accept a project formula as the setting.
C6: A-PRM-1 MUST report the error "No printer is chosen", or "This part has no stock", for a formula that uses a value which is not there, and keep the last value.
C7: A-UI-1 MUST show these rows with a lock, and link "From ‹profile or stock›" to the place where the value can be changed.
C8: A-PROF-1 MUST supply the profile values as data, so that a test profile can stand in for a real one.
V1: A formula with printer.slip and one with stock.thickness are read while the printer and the stock are changed.
<!-- file: TC-1.md -->
---
id: TC-1
title: Slip from the printer
verifies: [C1, C3, C4, C8]
---

Framework: GoogleTest.

**Given** the test profiles P1 (slip 0.2, nozzle 0.4) and P2 (slip 0.25), and fit_w = 20 + printer.slip.

**When** P1 is chosen, then P2; then printer.slip is set to 0.3 from the project.

**Then** fit_w is 20.2 and then 20.25; the last is refused with "printer.slip is set in the printer profile P2".
<!-- file: TC-2.md -->
---
id: TC-2
title: Plywood
verifies: [C2, C4]
---

Framework: GoogleTest.

**Given** the part Side with 3/4 in plywood (actual 0.71 in), the part Back with 1/4 in plywood (actual 0.2 in), and a dado width of stock.thickness in each.

**When** both are read, and Side's stock becomes one with an actual thickness of 0.75 in.

**Then** they are 0.71 and 0.2 in, and then 0.75 and 0.2 in.
<!-- file: TC-3.md -->
---
id: TC-3
title: Set a rail's length
verifies: [C5]
---

Framework: GoogleTest.

**Given** a library part "rail" with the exposed setting length, and rail_len = travel + 100 with travel = 500.

**When** rail.length is set to =rail_len; then the project formula half = rail.length / 2 is added; then travel becomes 1000.

**Then** the rail is 600 and half 300; then 1100 and 550.
<!-- file: TC-4.md -->
---
id: TC-4
title: No printer, no stock
verifies: [C6]
---

Framework: GoogleTest.

**Given** fit_w = 20 + printer.slip with P1 chosen.

**When** the printer is removed from the project; a part without stock uses stock.thickness.

**Then** fit_w has the error "No printer is chosen" and keeps 20.2; the second has "This part has no stock".
<!-- file: TC-5.md -->
---
id: TC-5
title: The locked rows
verifies: [C7]
---

Framework: Qt Test.

**Given** a project with P1 chosen.

**When** the Printer heading is opened, a row's field is clicked, and then its link.

**Then** the rows are read-only with a lock and "From P1", and the link opens the profile.
<!-- file: prose.md -->
**Requirement.** Some values come from outside the project. printer.slip, printer.press, printer.run, printer.clear and printer.nozzle come from the chosen printer's profile. stock.thickness comes from the stock of the part that uses it: 0.71 in for 3/4 in plywood. They can be used in any formula and are shown with a lock. Here they cannot be changed; a link leads to the profile or the stock where they can.

When another printer or stock is chosen, or the profile changes, everything that uses the value follows. If there is no printer or no stock, the formula says so and keeps its last value.

The settings of a library part, such as rail.length, are the other way round: they can be used under the part's name and can be set from a project formula.

**Rationale.** A fit belongs to the printer, not to the project. With a read-only value, moving to another printer needs no edit, and nobody tunes a shared profile by accident from within a project.

**Verification.** A formula with printer.slip and one with stock.thickness are read while the printer and the stock are changed.

- TC-1 (GoogleTest): Slip from the printer.
- TC-2 (GoogleTest): Plywood.
- TC-3 (GoogleTest): Set a rail's length.
- TC-4 (GoogleTest): No printer, no stock.
- TC-5 (Qt Test): The locked rows.
