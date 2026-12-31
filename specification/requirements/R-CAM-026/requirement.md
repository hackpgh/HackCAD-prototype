---
id: R-CAM-026
title: Bit changes follow the machine's profile
status: active
version: pending
rev: 2
page: REQ.CAM
slot: reqs
order: 26
source: [F-CAM-5.AC5, F-CAM-5.C5, F-CAM-5.C6, F-CAM-5.AC4]
constrained_by: [A-CAM-3, A-PROF-1]
design: [DLG-CAM-03.E1, DLG-CAM-03.E2, DLG-CAM-04.E5, DLG-CAM-04.E6, DLG-CAM-04.S4]
requires: [R-CAM-024, R-CAM-025]
hash: f57b4cc6491c
refs: [A-CAM-3, A-PROF-1, A-UI-1]
pins: [specification@0.21.4]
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
C14: A-PROF-1 MUST keep a template in the mode "one file per setup" invalid when its bit-change block holds neither a program stop (M0) nor a tool change (M6) that the profile lists as known.
C15: A-CAM-3 MUST refuse a job with a tapping operation unless the profile allows tapping, the G-code switches the spindle, and the template has a block that turns the spindle backwards.
C16: A-UI-1 MUST say, where Z is touched off by hand at a stop, that not every sending program allows that, and what to do when it does not.
V1: In every file with more than one bit, an independent reader finds each change made at the safe height, with the spindle stopped, and the spindle running again before the bit goes down.
