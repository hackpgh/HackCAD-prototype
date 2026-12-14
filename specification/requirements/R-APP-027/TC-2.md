---
id: TC-2
title: Messages from the core
verifies: [C2, C5]
---

GoogleTest and Qt Test.

**Given** a catalogue that puts the value before the noun and has separate forms for one and several, and the core's register of messages.
**When** the message "bodies exported" is shown for 1 and for 3.
**Then** the core sent only an ID with `count`; the two texts use the right forms and order; and every registered message ID has an English text.
