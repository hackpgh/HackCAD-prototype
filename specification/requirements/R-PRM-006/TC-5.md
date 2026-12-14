---
id: TC-5
title: Refused text stays
verifies: [C8]
---

Framework: Qt Test.

**Given** a length field.

**When** "12 +" and Enter are typed.

**Then** the field keeps "12 +" with the reason under it, and the value in force is the former one.
