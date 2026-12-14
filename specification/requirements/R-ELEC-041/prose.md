**Requirement.** After placement, HackCAD routes the copper side on a fine grid at the bit's rules. Supply and ground come first, then the other nets from short to long. A net that blocks another is taken up and tried again, for at most 10 rounds. Locked traces stay.

The result never breaks the rules. A connection that does not fit stays open, and the result says what is in its way: "5V has to cross D2." For each open connection a jumper is worked out and offered; the board gets it only when the member accepts. On the night light at least 9 of 10 connections are routed this way.

With the priority Fewest jumpers the router looks for the fewest open connections. With Smallest board a smaller outline comes first. A board with 30 parts and 60 connections takes at most 5 s. Double-sided boards are routed net by net with Route assist.

**Rationale.** Small boards with through-hole parts suit a simple grid router in HackCAD's own core (SRC-15#p45). SRC-28#p13 adds jumpers without asking; the tutorial, which is newer and is the acceptance scenario, shows the open connection and lets the member decide (SRC-21#p10–p12), so that is what is built. Freerouting for double-sided boards is not planned in version 1. Rounds and times are assumed.

**Verification.** Core tests route the night light, a board that cannot be routed on one side, and a large generated board. The stage gate is a night light that was laid out automatically, milled on the space's CNC, and works when it is plugged in.
