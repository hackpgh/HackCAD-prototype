---
id: TC-9
title: A shared machine that fails
verifies: [C13]
---
**Runner.** GoogleTest (core)
**Given** a machine in the space library with a confirmed test, and a member who tests it again, and others who have own versions of it, with the same and with other values.
**When** the member reports that X went the wrong way; and once more after somebody else has shared another version.
**Then** the first time the machine in the space library is Not ready for everybody, with a new version that names the member and what was wrong, and its other values are unchanged. The versions of the others are Not ready with the same reason, also after the space has a repaired version and after a good report on a test file from before, until a new test of their own confirms them. The second time the version of the other stays as it is, and the member reads that the others are not warned.
