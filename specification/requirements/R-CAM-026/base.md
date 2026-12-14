---
id: R-CAM-026
title: Bit changes follow the machine's profile
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 26
source: [F-CAM-5.AC5, F-CAM-5.C5, F-CAM-5.C6, F-CAM-5.AC4]
constrained_by: [A-CAM-3, A-PROF-1]
design: [DLG-CAM-03.E1, DLG-CAM-03.E2, DLG-CAM-04.E5, DLG-CAM-04.E6, DLG-CAM-04.S4]
requires: [R-CAM-024, R-CAM-025]
hash: b77442a35e62
---

C1: A-CAM-3 MUST write one file per setup, with the bit changes inside it, for a profile in the mode "one file per setup", and one file per bit in running order, numbered from 01, for a profile in the mode "one file per bit".
C2: A-CAM-3 MUST write these steps before every bit change, in this order: a move in Z alone to the safe height, the spindle stopped, and a wait of at least 3 s.
C3: A-CAM-3 MUST write at the change exactly the template's bit-change block with its named places filled in.
C4: A-CAM-3 MUST NOT write M6, a pause, a probing move or any other command in place of a block that is empty.
C5: A-CAM-3 MUST write these steps after every bit change, in this order: units, absolute distance, plane and work offset again; a move in Z alone to the safe height; the spindle started at the new speed with its wait; the move in X and Y; and only then the move down.
C6: A-CAM-3 MUST treat Z as unknown after a bit change until the block says how it was measured again (by the bitsetter, or by the member touching off at the pause).
C7: A-CAM-3 MUST NOT write or work out a tool length or a Z offset of its own.
C8: A-PROF-1 MUST keep a template in the mode "one file per setup" invalid unless its bit-change block is not empty and declares how Z is measured again (by a bitsetter or by hand) and, for a bitsetter, who starts the measurement, the G-code or the controller.
C9: A-CAM-3 MUST refuse a post, or a one-file-per-bit file after the first, that needs Z touched off by hand on a surface that an earlier operation has cut away.
C10: A-CAM-3 MUST offer a zero at the bottom of the stock in that case.
C11: A-CAM-3 MUST write, for a profile whose spindle is switched by hand, a program stop (M0) at the safe height with a comment at every point where the spindle has to start or stop, telling the member to switch it on at the stated speed or off, including at the start and the end of the file.
C12: A-CAM-3 MUST write no bit change into a one-file-per-bit file.
C13: A-CAM-3 MUST state in its summary which bit to fit and that Z must be touched off before it runs.
V1: In every file with more than one bit, an independent reader finds each change made at the safe height, with the spindle stopped, and the spindle running again before the bit goes down.
<!-- file: TC-1.md -->
---
id: TC-1
title: One file per setup
verifies: [C1, C2, C3, C4, C5]
---

**Runner.** GoogleTest (core)

**Given** a job with three bits, and a test template whose bit-change block is "(TEST CHANGE T{tool number})", with bitsetter and started by the controller.

**When** it is posted.

**Then** there is one file; at both changes the interpreter finds a Z move to the safe height, spindle stop, wait, the test block, the modes again, a Z move, spindle start with its wait, X and Y, and then the move down.
<!-- file: TC-2.md -->
---
id: TC-2
title: Empty block
verifies: [C3, C4, C8]
---

**Runner.** GoogleTest (core)

**Given** a profile in the mode "one file per setup" with every value except the bit-change block, and jobs with one and with three bits.

**When** each is posted.

**Then** both are refused with "the bit-change commands have not been set up", no file is written, and the text M6 appears nowhere.
<!-- file: TC-3.md -->
---
id: TC-3
title: Half a block
verifies: [C8]
---

**Runner.** GoogleTest (core)

**Given** blocks that leave out how Z is measured again, and who starts the bitsetter.

**When** each template is checked.

**Then** each is invalid and the missing statement is named.
<!-- file: TC-4.md -->
---
id: TC-4
title: One file per bit
verifies: [C1, C12, C13]
---

**Runner.** GoogleTest (core)

**Given** the same three-bit job in the mode "one file per bit".

**When** it is posted.

**Then** files 01, 02 and 03 are in running order, each has one bit, a full start and end and no bit change, and 02 and 03 tell the member to touch off Z.
<!-- file: TC-5.md -->
---
id: TC-5
title: No length is carried over
verifies: [C6, C7]
---

**Runner.** GoogleTest (core)

**Given** a three-bit job whose tools stick out by 20, 30 and 45 mm.

**When** it is posted in both modes, and then with the lengths changed to 45, 20 and 30 mm.

**Then** the files hold no tool length or offset command outside the block, and the coordinates are the same for both sets of lengths.
<!-- file: TC-6.md -->
---
id: TC-6
title: The zero surface is gone
verifies: [C9, C10]
---

**Runner.** GoogleTest (core)

**Given** zero on the stock's top, a facing operation over it with T1 and a pocket with T2, on a machine where Z is touched off by hand.

**When** it is posted in both modes, and then with zero at the bottom.

**Then** both are refused with the reason and the offer of a bottom zero; with the bottom zero they are posted; with a bitsetter the first job is posted.
<!-- file: TC-7.md -->
---
id: TC-7
title: A spindle switched by hand
verifies: [C11]
---

**Runner.** GoogleTest (core)

**Given** the shipped Shapeoko profile and a job with two bits.

**When** it is posted.

**Then** the file starts with an M0 that says to switch the spindle on and ends with one that says to switch it off; before the change there is an M0 with "switch the spindle off", and after it one with "switch the spindle on" and the speed, both at the safe height.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: A change on the Genmitsu
verifies: [C2, C5, C6, C7]
---

**Runner.** manual, on the machine

**Given** the block supplied by the space, a profile with measured travel, two bits of clearly different length, foam as the work, and a second person at the emergency stop.

**When** a dry run with one change is run, and then a cut 1 mm deep with each bit.

**Then** the spindle stops and is clear before the change, the bitsetter measures the new bit, the spindle runs again before the bit goes down, and both cuts are 1 mm deep within 0.1 mm.
<!-- file: prose.md -->
**Requirement.** A machine profile says whether a job is written as one file per setup, with the bit changes inside it, or as one file per bit for machines that cannot change during a job. What happens at a change comes from the machine's template. HackCAD itself makes sure that the bit is clear of the work, that the spindle is stopped, and that the length of the old bit is never used for the new one. **Open point:** the Genmitsu runs controller software written by the space, with a bitsetter that measures Z again after each change (SRC-31). Two facts are still unknown: the command that this controller expects for a bit change, and whether the G-code or the controller starts the bitsetter. They are not guessed. Until the space supplies that block, the Genmitsu's template has an empty bit-change block, its profile cannot be Ready, and nothing can be posted to it, not even a job with a single bit.

- The G-code post must write one file per setup, with the bit changes inside it, for a profile in the mode "one file per setup", and one file per bit in running order, numbered from 01, for a profile in the mode "one file per bit".
- The G-code post must write these steps before every bit change, in this order: a move in Z alone to the safe height, the spindle stopped, and a wait of at least 3 s.
- The G-code post must write at the change exactly the template's bit-change block with its named places filled in, and must not write M6, a pause, a probing move or any other command in place of a block that is empty.
- The G-code post must write these steps after every bit change, in this order: units, absolute distance, plane and work offset again; a move in Z alone to the safe height; the spindle started at the new speed with its wait; the move in X and Y; and only then the move down.
- The G-code post must treat Z as unknown after a bit change until the block says how it was measured again (by the bitsetter, or by the member touching off at the pause), and must not write or work out a tool length or a Z offset of its own.
- The profile store must keep a template in the mode "one file per setup" invalid unless its bit-change block is not empty and declares how Z is measured again (by a bitsetter or by hand) and, for a bitsetter, who starts the measurement, the G-code or the controller.
- The G-code post must refuse a post, or a one-file-per-bit file after the first, that needs Z touched off by hand on a surface that an earlier operation has cut away, and must offer a zero at the bottom of the stock in that case.
- The G-code post must write, for a profile whose spindle is switched by hand, a program stop (M0) at the safe height with a comment at every point where the spindle has to start or stop, telling the member to switch it on at the stated speed or off, including at the start and the end of the file.
- The G-code post must write no bit change into a one-file-per-bit file, and must state in its summary which bit to fit and that Z must be touched off before it runs.

**Rationale.** A bit that is 10 mm longer than the last one is driven 10 mm into the work, or the table, if the old length is kept. That is why no length is carried over and why an incomplete template blocks posting instead of falling back on a common command such as M6, which another controller might ignore or interpret differently. The mode "one file per bit" replaces the per-tool files of SRC-21#p14 for machines that cannot change during a job. For the Shapeoko, the space's sender is **assumed** to allow Z to be touched off at a program stop; the manual test of the shipped profile confirms it.

**Verification.** GoogleTest uses a made-up test template for machines with a bitsetter, because the real block is not known. It covers the order of the steps, empty and incomplete blocks and both file modes. The change on the Genmitsu is a manual test that can only run once its block is supplied. In every file with more than one bit, an independent reader finds each change made at the safe height, with the spindle stopped, and the spindle running again before the bit goes down.
