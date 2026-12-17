---
id: SCR-SHELL-05.CR-4
target: SCR-SHELL-05
kind: correction
version: 0.9.1
date: 2026-12-17
issue: "#38"
summary: "as built (#38): picture cards 56 x 40 px, the bar 65 px taller (70 px on macOS); compact buttons show the name; hover card under the button; toggle at the right end, hidden below 640 px; sketch bar stays compact; the offer counts the built tools on the bar; a test, not the build, checks pictures and descriptions"
pins: [definition@0.5.0]
from: 0edf75b2d0cc
to: 668e7dba14f7
---

## Clauses

@ E3 edit
~ Picture card | the tool's picture, name and description | [-before-and-after-]{+a 56 × 40 px+} picture,{+ the+} name ("Fillet") and three to five words ("Round an [-edge");-]{+edge") in two lines at most;+} the toolbar is [-about 76-]{+65+} px taller{+ (34 to 99 px at 100 %; 70 px, 34 to 104 px, in the macOS window); a tool that cannot be used keeps its picture and has a grey name+}
@ E4 edit
~ Compact button | the tool's[- icon and-] name | used when pictures are [-hidden-]{+hidden, and always on the sketch toolbar+}
@ E5 edit
~ "Show pictures" / "Hide pictures" toggle | the member's setting | {+a small flat button +}at the right end of the [-toolbar,-]{+Model+} [-left-]{+toolbar;+} [-of "Finish sketch"-]{+hidden+} in a [-sketch-]{+window lower than 640 px at 100 %, where the toolbar shows compact buttons without changing the setting+}
@ I4 edit
~ pausing for half a second on E4 shows E3 as a {+larger +}card [-beside-]{+(112 × 80 px picture) under+} the button,{+ or above it where there is no room,+} with the shortcut{+ and why the tool cannot be used; it replaces the tooltip and goes when the pointer leaves or presses+}

## Files

(none)
