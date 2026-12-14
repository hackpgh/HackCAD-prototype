---
id: R-CAM-004
title: Machine profiles that ship with HackCAD
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 4
source: [F-CAM-5.AC4, F-CAM-5.C5, F-CAM-6.C1]
constrained_by: [A-PROF-1, A-CAM-3]
design: [DLG-CAM-01.E1, DLG-CAM-01.S3, DLG-CAM-03.E1]
requires: [R-CAM-001]
hash: ddb6e538722b
---

C1: A-PROF-1 MUST hold, for each machine, its travel in X, Y and Z, the maximum feed in X/Y and in Z, the lowest and highest spindle speed, who starts the spindle (the G-code or the member by hand), the output units, the file mode, the way Z is measured again after a bit change, bitsetter, probe and tapping support, axis directions and scales, a dialect template, and where each value came from (measured, published or not set).
C2: A-PROF-1 MUST report a profile as Ready only when all travels, feeds and spindle speeds are finite and greater than zero, the lowest spindle speed is not above the highest, the template is valid, and no air-cut confirmation is outstanding.
C3: A-PROF-1 MUST report a profile whose file mode is one file per setup as Not ready while its template's bit-change block is empty.
C4: A-PROF-1 MUST work out readiness from the stored values every time it is asked.
C5: A-PROF-1 MUST ignore any readiness flag found in a file.
C6: A-PROF-1 MUST ship "Shapeoko 3 XL" with travel 812 x 406 x 76 mm marked "published", one file per setup with a pause for each bit, Z touched off by hand at the pause, a spindle switched by hand, and no probe.
C7: A-PROF-1 MUST ship "Genmitsu (HackPGH)" with one file per setup, bit changes during the job, bitsetter yes and probe yes, and with its travel, feeds, spindle range and bit-change block not set.
C8: A-PROF-1 MUST list by name every value that keeps a profile from being Ready.
V1: On a fresh installation the Shapeoko is Ready, and the Genmitsu is Not ready with its travel and its bit-change commands both named.
<!-- file: TC-1.md -->
---
id: TC-1
title: The Shapeoko ships ready
verifies: [C1, C6]
---

**Runner.** GoogleTest (core)

**Given** a fresh profile library.

**When** the profile "Shapeoko 3 XL" is read.

**Then** travel is 812 x 406 x 76 mm marked "published", the spindle is switched by hand, the file mode is one file per setup, and the profile is Ready.
<!-- file: TC-2.md -->
---
id: TC-2
title: The Genmitsu ships not ready
verifies: [C3, C7, C8]
---

**Runner.** GoogleTest (core)

**Given** a fresh profile library.

**When** "Genmitsu (HackPGH)" is read, then given travel 300 x 180 x 45 mm, feeds and a spindle range.

**Then** it is Not ready at first, naming travel X, Y and Z, both feeds, the spindle range and the bit-change block; afterwards it is still Not ready and names only the bit-change block.
<!-- file: TC-3.md -->
---
id: TC-3
title: Readiness cannot be forged
verifies: [C2, C4, C5]
---

**Runner.** GoogleTest (core)

**Given** a valid profile.

**When** in turn: travel Z is 0, travel X is NaN, the highest feed is -1, spindle lowest 20000 is above highest 10000, and a file says "ready: true" with no travel.

**Then** each is Not ready and the faulty value is named.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: The Shapeoko's values match the machine
verifies: [C6]
---

**Runner.** manual, on the machine

**Given** the space's Shapeoko 3 XL, homed or at its front-left end, with no bit fitted.

**When** staff jog X, Y and Z from end to end, read the position, and check the spindle switch and how the sender behaves at a pause.

**Then** each travel is at least the profile's value, the spindle control matches, and Z can be touched off again at a pause; any difference is corrected in the profile before the first cut.
<!-- file: prose.md -->
**Requirement.** HackCAD ships two CNC profiles, the Shapeoko 3 XL and the space's Genmitsu. A profile is either Ready or Not ready. Readiness is always worked out from its contents, so nobody can simply tick it. The Shapeoko is Ready. The Genmitsu is Not ready: its travel has not been measured and the bit-change commands of the space's own controller are not known.

- The profile store must hold, for each machine, its travel in X, Y and Z, the maximum feed in X/Y and in Z, the lowest and highest spindle speed, who starts the spindle (the G-code or the member by hand), the output units, the file mode, the way Z is measured again after a bit change, bitsetter, probe and tapping support, axis directions and scales, a dialect template, and where each value came from (measured, published or not set).
- The profile store must report a profile as Ready only when all travels, feeds and spindle speeds are finite and greater than zero, the lowest spindle speed is not above the highest, the template is valid, and no air-cut confirmation is outstanding.
- The profile store must report a profile whose file mode is one file per setup as Not ready while its template's bit-change block is empty.
- The profile store must work out readiness from the stored values every time it is asked, and must ignore any readiness flag found in a file.
- The profile store must ship "Shapeoko 3 XL" with travel 812 x 406 x 76 mm marked "published", one file per setup with a pause for each bit, Z touched off by hand at the pause, a spindle switched by hand, and no probe.
- The profile store must ship "Genmitsu (HackPGH)" with one file per setup, bit changes during the job, bitsetter yes and probe yes, and with its travel, feeds, spindle range and bit-change block not set.
- The profile store must list by name every value that keeps a profile from being Ready.

**Rationale.** A guess here can drive a machine into its end stops. The developer decided that the Genmitsu must not post until its travel is entered, and that it changes bits during a job (SRC-31). The mill stand tutorial shows a library mill with 11.8 x 7.1 in of travel (SRC-23#p16); that figure is an example, has no Z, and is deliberately not filled in. **The Shapeoko's travel** is the smaller of two published listings, because no source document gives a measured value: 32 x 16 x 3 in (812.8 x 406.4 x 76.2 mm) at [SparkFun](https://www.sparkfun.com/shapeoko-xl-z-plus-no-router-69mm.html), against 33 x 16 x 3 in at [Easel](https://easel.com/partners/machines/carbide3d-shapeoko-3) (both checked 2026-12-14 through search results; no official Carbide 3D data sheet was found). **Assumed:** its hand-switched spindle and hand touch-off. All three must be confirmed on the space's machine before the stage S10 gate.

**Verification.** GoogleTest reads the shipped profiles and takes required values away one at a time. A manual check compares the Shapeoko's profile with the real machine. On a fresh installation the Shapeoko is Ready, and the Genmitsu is Not ready with its travel and its bit-change commands both named.
