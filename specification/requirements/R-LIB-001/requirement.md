---
id: R-LIB-001
title: Store library parts as data only
status: active
version: 0.20.18
rev: 2
page: REQ.LIB
slot: reqs
order: 1
source: [F-LIB-1.C2, F-LIB-1.C4, F-LIB-1.C6, F-LIB-3.C6, F-LIB-1.AC7, F-LIB-1.AC8]
constrained_by: [A-LIB-1, A-FILE-1, M-LIB-1, M-PART-1, A-BLD-1]
design: [UXR-LIB-001]
hash: f4fdbe70cf38
pins: [specification@0.21.1]
refs: [A-BLD-1, A-FILE-1, A-LIB-1, M-LIB-1]
---

C1: A-LIB-1 MUST load a library part from one file that holds a parametric part, its open settings, a size table, connectors, a footprint and metadata, as listed in M-LIB-1.
C2: A-LIB-1 MUST refuse a file with an unknown step type, a missing required field, a size that names an unknown setting, or an ID already in use in that library, and name the fault.
C3: A-LIB-1 MUST NOT run, load or pass on any code, macro, script or link from a library file, and MUST refuse a file that contains an entry of an unknown kind.
C4: A-LIB-1 MUST refuse files over 20 MB, over 2,000 steps or over 10,000 size rows before it evaluates them.
C5: A-LIB-1 MUST supply the source of the dimensions for each part, and "Source not stated" when the field is empty.
C6: A-FILE-1 MUST store a copy of each library part that a project uses, with its version, inside the project file.
C7: A-BLD-1 MUST build every size of every built-in part in CI and fail when one does not build or has no source.
C8: A-LIB-1 MUST go on loading the other parts of a library when a file is refused, for being too large, faulty, having an ID already taken, or holding a script or a link, and MUST list each refused file with its reason.
V1: The shipped library and a set of faulty files are loaded.
