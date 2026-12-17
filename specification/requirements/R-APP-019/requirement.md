---
id: R-APP-019
title: Library and update packages are verified
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 19
source: [F-APP-5.AC6, F-APP-5.C7, SRC-15#p58, SRC-15#p51]
constrained_by: [A-LIB-1, A-BLD-1]
hash: 310700c561b8
pins: [specification@0.10.28]
---

C1: A-LIB-1 MUST install a library or update package only when its signature is valid for a key built into the app or added by the space admin.
C2: A-LIB-1 MUST refuse an unsigned package, a changed one, or one signed with an unknown key, name the reason, and leave the installed library unchanged.
C3: A-LIB-1 MUST refuse a template that holds anything other than documented data, such as a script, an executable or a link outside the package.
C4: A-LIB-1 MUST install a package completely or not at all.
C5: A-LIB-1 MUST refuse a package older than the installed one unless the admin confirms it.
V1: Changing any byte of a package makes it fail.
