**Requirement.** Auto layout first places the parts, then routes the board (R-ELEC-041). It runs after a promotion, and later on request for the whole board or only for the selected parts.

Placement starts from where the parts are, so the board still looks like the breadboard. Connectors and switches go to the edges, the controller to the middle, and decoupling capacitors next to their pins. Parts are turned in quarter turns to avoid crossings. The method is the one chosen in the experiment of R-ELEC-019.

The member's decisions come first:

- a part that is locked or fully placed never moves;
- a part that is partly placed, for example aligned on a line, moves only along that line;
- with Selected parts, everything else counts as locked.

No parts overlap, and all stay 2 mm inside the edge. If that is impossible, nothing changes and the parts that do not fit are named. The same board gives the same result, and Try again uses another starting seed. Smaller board looks for a smaller outline, in steps of 1 mm, that still routes as many connections. Placement takes at most 2 s for 30 parts, can be stopped, and is one undo step together with the routing.

**Rationale.** Starting from the arrangement that was tested, and never touching what the member fixed, keeps the result recognisable (UF-106, SRC-28#p13). The distances, steps and time are assumed.

**Verification.** Core tests run ten seeds on the night light with locked and aligned parts. A shell test uses the buttons of the result card.
