---
id: R-CAM-025
title: Dialect templates and the file's summary
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 25
source: [F-CAM-5.C1, F-CAM-5.C3, F-CAM-5.AC1]
constrained_by: [A-CAM-3, A-PROF-1]
design: [DLG-CAM-03.E3]
requires: [R-CAM-024]
hash: 2d92ecd21ab6
pins: [specification@0.21.4]
---

C1: A-PROF-1 MUST read a template as data with these blocks: start, end, spindle start, spindle stop, bit change, probe, and the file's extension.
C2: A-PROF-1 MUST report a template with an unknown block or an unknown named place as invalid, with the line number.
C3: A-PROF-1 MUST allow only these named places: tool number, tool name, spindle speed, safe height, program name, units and wait time.
C4: A-PROF-1 MUST refuse a template whose start, end or spindle block moves X or Y, or in which any block changes units, or changes to incremental distance without changing back within the same block.
C5: A-PROF-1 MUST ship a generic RS-274 template that uses only G0, G1, G2, G3, G4, G17, G20, G21, G54, G90, G94, M0, M3, M5 and M2.
C6: A-PROF-1 MUST NOT use canned drilling cycles or M6 in it.
C7: A-CAM-3 MUST start every file with comments that give: the project and job, the setup and file number, the machine, the units, the stock's size, the zero in words, the flip sentence where there is one, each tool's number, name, drawer and speed, the dry-run state, the run time, the date and HackCAD's version.
C8: A-CAM-3 MUST turn project names, tool names and every other text from the member into plain ASCII without round brackets, semicolons, percent signs or line breaks before writing them into a comment.
C9: A-CAM-3 MUST keep every line at 70 characters or less.
V1: A machinist can tell from the first lines of a file which side, bits and zero it needs.
<!-- file: TC-1.md -->
---
id: TC-1
title: Bad templates
verifies: [C1, C2, C3, C4]
---

**Runner.** GoogleTest (core)

**Given** templates with an unknown block, the place "{tool_lenght}", a start block with "G0 X0 Y0", one with "G20", and one with G91 and no G90.

**When** each is loaded.

**Then** each is invalid with its line number, and a profile that uses it is Not ready.
<!-- file: TC-2.md -->
---
id: TC-2
title: Only common commands
verifies: [C5, C6]
---

**Runner.** GoogleTest (core)

**Given** the generic template and jobs with every operation type.

**When** they are posted.

**Then** no other command word than those listed is found, and drilling is written as separate moves.
<!-- file: TC-3.md -->
---
id: TC-3
title: The router table's summary
verifies: [C7]
---

**Runner.** GoogleTest (core)

**Given** setup B of the router table.

**When** it is posted.

**Then** the opening comments hold "21 x 15 x 0.75 in", "top, front-left corner", the flip sentence, the tools with their drawers, "Setup B, file 2 of 2", and the dry-run state.
<!-- file: TC-4.md -->
---
id: TC-4
title: Hostile names
verifies: [C8, C9]
---

**Runner.** GoogleTest (core)

**Given** a project called "top) G0 Z-50 ;" with a line break, and a tool called "Fräser 6 mm (neu)".

**When** the job is posted.

**Then** the interpreter sees the same movements as for a project called "top", no comment holds a bracket inside it, and no line is longer than 70 characters.
<!-- file: prose.md -->
**Requirement.** What differs between controllers (how a file starts, how it ends, how a bit is changed, how a probe is used) is kept in a template file. Templates hold text with named places, and no program code. Each G-code file begins with a summary that a person can read.

- The profile store must read a template as data with these blocks: start, end, spindle start, spindle stop, bit change, probe, and the file's extension, and must report a template with an unknown block or an unknown named place as invalid, with the line number.
- The profile store must allow only these named places: tool number, tool name, spindle speed, safe height, program name, units and wait time.
- The profile store must refuse a template whose start, end or spindle block moves X or Y, or in which any block changes units, or changes to incremental distance without changing back within the same block.
- The profile store must ship a generic RS-274 template that uses only G0, G1, G2, G3, G4, G17, G20, G21, G54, G90, G94, M0, M3, M5 and M2, and must not use canned drilling cycles or M6 in it.
- The G-code post must start every file with comments that give: the project and job, the setup and file number, the machine, the units, the stock's size, the zero in words, the flip sentence where there is one, each tool's number, name, drawer and speed, the dry-run state, the run time, the date and HackCAD's version.
- The G-code post must turn project names, tool names and every other text from the member into plain ASCII without round brackets, semicolons, percent signs or line breaks before writing them into a comment.
- The G-code post must keep every line at 70 characters or less.

**Rationale.** Templates hold data only, as library items do (SRC-15#p58). The space's machines accept generic G-code (SRC-15#p55). The generic template leaves out canned cycles and M6 because many small controllers reject them. A project name such as "top) G0 Z-50" must not become a command. The length limit suits controllers with an 80-character line; it and the list of commands are assumed.

**Verification.** GoogleTest covers valid and invalid templates, the summary's contents and hostile names. A machinist can tell from the first lines of a file which side, bits and zero it needs.
