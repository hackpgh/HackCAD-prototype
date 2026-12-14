---
id: TC-4
title: Archives of other programs, and damaged ones
verifies: [C5, C7, C8]
---

GoogleTest, core; with the memory checks in the automatic builds.

**Given** a project file that another program packed again with deflate; archives with the same entry twice, an index that gives the same bytes to several entries, or an encrypted entry; and 10,000 copies of good files with one to four random bytes changed, some with the end cut off.
**When** each is read and its entries are unpacked.
**Then** the first gives the same project as the original, the next three give an error, and no copy causes a crash, a memory error or more output than the limit.
