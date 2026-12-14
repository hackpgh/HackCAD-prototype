---
id: TC-2
title: Two sides and the revision mark
verifies: [C2, C8]
---

GoogleTest.
Given a double-sided board with a bottom pad at X 10, then the snapshot gives that pad X 10 and side bottom.
When the snapshot is taken twice, then the hashes are equal; when a part is moved by 0.1 mm, then they differ, the job is marked out of date, and posting returns `job_out_of_date`.
When only the silkscreen is changed, then the hash is the same.
