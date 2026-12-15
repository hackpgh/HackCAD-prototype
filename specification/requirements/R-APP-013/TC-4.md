---
id: TC-4
title: Cancel while sending
verifies: [C6]
---

Qt Test, shell.

**Given** a server that takes the request and answers only after the checks.
**When** "Send report" is clicked, the viewport is orbited, and "Cancel" is clicked once the view has turned 10 times and the request has arrived.
**Then** the viewport turned during the wait, with no more than 0.5 s between two turns; the click came back within 0.5 s; the form returns within 0.5 s with its text; and no success message follows, also after the server has answered. Because a busy computer holds up programs too, this is done up to 5 times, and the best time of each of the three counts.

Sending that holds up the window on purpose, until the answer, in the click or after it, has to fail these checks.
