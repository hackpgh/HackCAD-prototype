**Requirement.** A card under the board reports the result of auto layout: "Routed 9 of 10 connections · 0 jumpers · board 70 × 50 mm", and whether the design check passed. Below it, each open connection says what is in its way: "5V has to cross D2." Pointing at that line highlights both.

From the card the member can:

- add the proposed jumper for one connection, or for all that are open; a ghost shows it first;
- Try again for another arrangement;
- look for a Smaller board.

Each of these can be undone in one step.

The number of connections is counted in one place. The card, the tree ("Connections 9 / 10"), the status bar and the design check therefore always agree. The tree lists trace segments only when the row is opened. The status block shows how many parts are still free once at least one is locked or constrained. Before that it reads 0 free, as in the tutorial.

**Rationale.** A bare failure does not help; the tutorial review praised the card because it names the stuck connection and the trace in its way. Two different counts looked like a contradiction (UF-114, SRC-21#p16).

**Verification.** Shell tests read the card, tree and status for a stored result with one open connection and use each button.
