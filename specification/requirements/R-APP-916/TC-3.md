---
id: TC-3
title: Bad queries are refused
verifies: [C4, C5, C6]
---

**Given** a context with a document, and one that was closed.
**When** `hc_query` is called with an unknown view, with arguments that are not JSON, with null pointers, and on the closed context.
**Then** each call returns an error status and not a crash, and `hc_last_error` names the reason; the unknown view is the not-found status; and the schema version is the same before and after the added views.
