Places parts and routes traces so that a member's tested breadboard becomes a board that can be milled. Placement starts from the breadboard arrangement, moves only parts and directions that are free, and leaves fixed parts alone (SRC-15#p32). Routing is a grid maze router for single-sided through-hole boards, small enough to run live while a part is dragged; when a trace has no path it adds a jumper rather than giving up (SRC-15#p45, SRC-28#p13).

The same router helps with hand routing: route assist runs one net at a time and pushes neighbouring traces aside within the clearance. Hand-drawn and locked traces are never moved.

The quality of automatic placement is a known risk, so a short spike on the tutorial boards comes first (SRC-15#p62). Double-sided boards are routed by hand in version 1. Freerouting could be run as a separate program through its file format, but it is GPL and no stage includes it.
