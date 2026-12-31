---
title: "Requirements: Fabrication process"
spec_version: 0.21.4
status: draft
updated: 2026-12-30
page_id: REQ.FAB
---

# Requirements: Fabrication process

### R-FAB-001 — A process on every body

**Requirement.** Every body is made in exactly one way: print, cut, laser, CNC, cast, bought or ref (reference only). New bodies start with the usual one for the project type: cut for woodworking, print for 3D print and electronics, CNC for machining. A library part is bought unless its entry says otherwise; a part that members made themselves starts like any other body; a part inserted as a reference is ref, and one inserted as a footprint is bought, and both change only with Insert as. Pieces of a split body and copies in a pattern or a mirror start with the process of the body they came from. A change of the project type leaves every body as it was: the project then keeps the process of each body that would have changed, so a printed body keeps the Print tab open in a woodworking project too. The member clicks the chip beside a body to change it, for several bodies at once if they are selected, and can undo it in one step. The chip shows an icon and a word, and a colour: print blue, cut amber, laser red, CNC orange, cast slate, bought pink, ref grey. The list "Process" above the tree narrows it to the bodies made in one way.

**Rationale.** One project mixes shops (SRC-15#p46), so the process belongs to the part and not to the project. Names and colours are from SRC-18#p29. The starting process for electronics projects is assumed, because their own bodies are mostly printed cases.

**Verification.** GoogleTest for the rules, Qt Test for the chip.

---

### R-FAB-002 — Reference bodies stay out of everything that is made

**Requires:** R-FAB-001

**Requirement.** A body marked ref is something to design around, such as the mill on its stand. It takes part in overlap checks and measurements, and in nothing else: not in files for the printer or the laser, not in the cut list, the order, the layout or the plans, and not in the bill of materials. Bought parts are not exported either, but they are in the bill of materials. Print plates, the check against the printer's bed and the filament take only print bodies, and cut lists only cut ones. One rule in the core says which bodies count in which output (`core::print::counts`), and every output asks it, the cut list, the order, the layout (#81) and the plans' part pages (#82) among them. If a member picks one body by hand and exports just that, they get it, whatever its process.

**Rationale.** TU-2 (SRC-15#p21). Exporting a hand-picked body is assumed: a clear request should not be refused. It is offered only when that body alone is picked: among several, ref and bought ones are left out.

**Verification.** GoogleTest on a project with one body of each process.

---

### R-FAB-003 — Export by process

**Requires:** R-FAB-002

**Requirement.** Export by process shows one row per way of making things, with the number of parts and the files it will write. Export all then makes a folder with the project's name, and inside it one folder per process: the cut list (CSV) and the plans (PDF) for cut parts, one DXF per sheet material for the laser (true size, without an allowance for the width of the cut), one 3MF for the printer, the pattern's 3MF for castings, a STEP file per CNC part, and the wiring list for electronics. If one group cannot be written, it says why and the others are written. A part placed four times counts as four parts, and the laser file has it four times; the window names the drawn parts that are not placed while others are. Those are not in the cut list, and the laser file has them once. For the CNC there is one STEP file per part, however often it is placed. An existing folder is replaced only after asking, and only files with the same names are replaced: notes, and files of an earlier export that are not made any more, stay.

**Rationale.** The example is the mill stand (SRC-23#p17): Cut, Laser, Print and Electronics in a folder `mill-stand`. The files for cast and CNC groups are not in that example and are assumed; G-code comes from the CAM workspace. Each format is written by its own exporter, so a group is listed as "nothing to write yet" until its exporter exists: today cut (the cut list and the plans, which have the paper, the sheets and the order that the project keeps), laser, print and cnc are written; the pattern for castings and the wiring list come with their own requirements. The gap of 5 mm and the name without a stock are assumed.

**Verification.** GoogleTest on the folder; Qt Test on the list. Exporters that are not built yet (the wiring list, the pattern for castings) are replaced by stand-ins that write a marked file.

---

### R-FAB-004 — Filter the model tree by process

**Requires:** R-FAB-001

**Requirement.** Above the model tree, a filter lists All and the processes that occur in the project. Choosing one, such as print, leaves only those parts and the groups they are in, with a line that says so and a way back. The filter is only for looking: it hides nothing in the 3D view and changes nothing in the project. It stays on until cleared or the project is closed.

**Rationale.** UF-66, a Could, for projects with many parts (SRC-15#p29). It arrives with the bill of materials by process.

**Verification.** Qt Test.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.21.4 | 2026-12-30 | as built (#82): the choice, the order and the paper are kept with the project when the plans are exported (C6); a part that cannot be computed gets no page and is named (new C8, TC-4); what counts as a curved edge, templates ticked at first; as built (#81): the cut list, the order and the layout ask the same rule; the part pages of the plans come with #82 |
| 0.21.3 | 2026-12-27 | specification audit (#371): woodworking, fabrication, stock and architecture items as built; test cases backfilled; criteria linked to their clauses |
| 0.21.2 | 2026-12-27 | as built (#74): the process of every body with its chip, menu and filter, which bodies count in which output, and the export by process |
| 0.2.0 | 2026-12-14 | Page created |
| 0.21.3 | 2026-12-27 | specification audit (#371): woodworking, fabrication, stock and architecture items as built; test cases backfilled; criteria linked to their clauses |
| 0.21.2 | 2026-12-27 | as built (#74): the process of every body with its chip, menu and filter, which bodies count in which output, and the export by process |
| 0.2.0 | 2026-12-14 | Page created |
