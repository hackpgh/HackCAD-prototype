**Requirement.** When a part is dragged on a routed board, its traces stretch along at once, and a faint ghost stays at its old place. As soon as the pointer rests for 100 ms, and again after the drop, the nets that touch the part are routed again. Other traces are pushed aside where needed, as in Route assist. Nets that have nothing to do with the part are not routed again.

Locked traces, which includes all hand-drawn ones, never change. If the move breaks one of them or brings it too close to something, that is listed as an error. A move is never blocked: if there is no clean path, the trace is drawn across the other one and shown as an overlap (R-ELEC-044).

The new routing appears within 200 ms on a board with 30 parts and 60 connections. The move with everything that follows is one undo step. Tidy routing routes every net again that has no locked traces.

**Rationale.** Seeing traces follow while dragging is what makes it possible to improve a layout without knowing how to route (SRC-21#p11). The 100 ms pause is from the source, the 200 ms is assumed.

**Verification.** Core tests compare the board before and after moves. A shell test drags S1 and times the pause.
