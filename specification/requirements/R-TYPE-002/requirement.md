---
id: R-TYPE-002
title: Space profiles override built-in ones
status: active
version: 0.8.6
rev: 3
page: REQ.TYPE
slot: reqs
order: 2
source: [F-TYPE-2.AC1, F-TYPE-2.AC2, F-TYPE-2.AC3, F-TYPE-2.C2, F-TYPE-2.C3, SRC-15#p19]
constrained_by: [A-PROF-1]
design: [DLG-SHELL-03.E4]
requires: [R-TYPE-001]
hash: c91de5854e6f
refs: [A-PROF-1]
pins: [specification@0.19.15]
---

C1: A-PROF-1 MUST read profiles from the built-in set and then from `profiles/` in the configured space folder, where a file with the same ID replaces only the keys it contains.
C2: A-PROF-1 MUST add a file with a new ID as an extra project type.
C3: A-PROF-1 MUST check each file against the profile schema, ignore a faulty one completely, and report the file name, the key and the reason.
C4: A-PROF-1 MUST use the built-in profiles when the space folder cannot be reached within 2 s.
C5: A-PROF-1 MUST store the type ID in the project, and open a project whose type ID is unknown as the built-in type it was based on.
C6: A-PROF-1 MUST treat profiles as data only and never run or load code from them.
C7: A-PROF-1 MUST take each key that a file with a new ID leaves out from the built-in type named by its `basedOn`, as shipped, and MUST treat such a file without a valid `basedOn` as faulty.
V1: A space file that only reorders shelves changes nothing else.
