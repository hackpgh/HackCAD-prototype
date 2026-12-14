---
id: TC-3
title: Nothing is left out in silence
verifies: [C7, C8, C9]
---

**Given** a trial screen whose clauses have a fixed wording, a placeholder ‹name›, an example, an element that is not in the mockup and one without words (Qt Test `screens_test`).
**When** the check runs with each of them listed as built, hidden, doubled, reworded and not listed, and with mistakes in the list.
**Then** wording counts only when it is the same; the example and the other state are reported; the element without a picture fails until its state is named and then is looked for there; a control that is hidden, doubled or not listed fails; and each mistake in the list is named.
