---
id: R-CAM-002
title: The blank and the machine's travel
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 2
source: [F-CAM-1.AC1, F-CAM-1.AC3]
constrained_by: [A-CAM-1, A-PROF-1, A-LIB-1]
design: [SCR-CAM-01.E6, DLG-CAM-01.E2, DLG-CAM-01.E3, DLG-CAM-01.S2, DLG-CAM-01.S3]
requires: [R-CAM-001]
hash: 48a98073600a
---

C1: A-CAM-1 MUST offer three kinds of stock: the part's bounding box plus a margin in X and Y, an item from the stock library, and a chosen body.
C2: A-CAM-1 MUST default the margin to 12.7 mm (1/2 in) in projects that use inches and 10 mm in others.
C3: A-CAM-1 MUST refuse a negative margin.
C4: A-CAM-1 MUST refuse a blank that does not contain the part on every side, naming the side and the shortfall.
C5: A-CAM-1 MUST refuse to create a job whose blank is larger than the machine's X or Y travel, giving both sizes.
C6: A-CAM-1 MUST NOT turn the blank by itself to make it fit.
C7: A-CAM-1 MUST allow a job on a profile that has no travel yet, with the fit reported as unknown, never as fitting.
C8: A-UI-1 MUST keep Create job unavailable while the blank does not hold the part or does not fit the machine, with the reason beside the size.
C9: A-REND-1 MUST draw the blank as a translucent outline around the part.
V1: The 20 x 14 in top gives a 21 x 15 in blank that fits, and an oversized blank cannot become a job.
<!-- file: TC-1.md -->
---
id: TC-1
title: The tutorial's blank
verifies: [C1, C2, C3]
---

**Runner.** GoogleTest (core)

**Given** a 20 x 14 x 0.75 in part in an inch project and a machine with 838 x 431 mm travel.

**When** a job with the default margin is requested.

**Then** the blank is 21 x 15 x 0.75 in (533.4 x 381.0 x 19.05 mm) and the fit is "fits".
<!-- file: TC-2.md -->
---
id: TC-2
title: Too large for the machine
verifies: [C5, C6]
---

**Runner.** GoogleTest (core)

**Given** the same machine and a 40 x 15 in blank.

**When** a job is requested.

**Then** it is refused with "40 x 15 in" and "33 x 17 in" in the message; a 16 x 32 in blank (which would fit if turned) is refused too.
<!-- file: TC-3.md -->
---
id: TC-3
title: A blank that does not hold the part
verifies: [C2, C3, C4]
---

**Runner.** GoogleTest (core)

**Given** the 20 x 14 in part.

**When** a margin of -1 mm is set, and then a stock item of 19 x 15 in is chosen.

**Then** both are refused; the second names the X side and a shortfall of 1 in.
<!-- file: TC-4.md -->
---
id: TC-4
title: Unknown travel is not a fit
verifies: [C7, C8]
---

**Runner.** Qt Test (shell)

**Given** Job setup is open.

**When** the Genmitsu profile without travel is chosen, and then a 40 x 15 in blank on the Shapeoko.

**Then** the first shows "not ready: travel missing" with no check mark and allows Create job; the second shows both sizes in red and Create job is unavailable.
<!-- file: TC-5.md -->
---
id: TC-5
title: The blank is visible
verifies: [C9]
---

**Runner.** Qt Test (shell)

**Given** the router table job.

**When** the part is viewed from the front.

**Then** a translucent box 21 in wide is drawn around the 20 in part, and the part can still be selected through it.
<!-- file: prose.md -->
**Requirement.** The blank is the part plus a margin, a stock-library item or another body. Its size is compared with the machine's travel before the job is created. This compares sizes only: HackCAD does not know where the blank sits on the machine.

- The toolpath engine must offer three kinds of stock: the part's bounding box plus a margin in X and Y, an item from the stock library, and a chosen body.
- The toolpath engine must default the margin to 12.7 mm (1/2 in) in projects that use inches and 10 mm in others, and must refuse a negative margin.
- The toolpath engine must refuse a blank that does not contain the part on every side, naming the side and the shortfall.
- The toolpath engine must refuse to create a job whose blank is larger than the machine's X or Y travel, giving both sizes, and must not turn the blank by itself to make it fit.
- The toolpath engine must allow a job on a profile that has no travel yet, with the fit reported as unknown, never as fitting.
- The app window must keep Create job unavailable while the blank does not hold the part or does not fit the machine, with the reason beside the size.
- The viewport must draw the blank as a translucent outline around the part.

**Rationale.** The first crash a novice meets is a blank that does not fit. The margin defaults come from the router table tutorial (SRC-20#p18); the metric default is assumed.

**Verification.** GoogleTest with the router table's numbers and with oversized, undersized and unknown cases; Qt Test for the dialog's states. The 20 x 14 in top gives a 21 x 15 in blank that fits, and an oversized blank cannot become a job.
