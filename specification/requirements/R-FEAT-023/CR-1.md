---
id: R-FEAT-023.CR-1
target: R-FEAT-023
kind: correction
version: 0.19.13
date: 2026-12-20
issue: "#45"
summary: "as built (#45): Fit panel with a fit drop-down, the gap section in the panel, Test fit as OK and five gap buttons; the Part it holds field of Extrude makes a socket; held parts are bodies made before; milled corners get reliefs; test pieces in a part of their own with the gap on a tab; values saved to the project's printer"
from: 6dee3fb87db2
to: 8cfd22e3f918
---

## Clauses

@ C1 edit
~ A-PRM-1 MUST size a [-hole, pocket-]{+hole+} or [-profile-]{+a socket+} from the part that goes in, enlarged per side by printer.clear for Clearance, printer.run for Running and printer.slip for Slip.
@ C6 edit
~ A-PRM-1 MUST use the gaps of the project's machine instead of the printer's [-for-]{+in+} [-parts-]{+a+} [-made-]{+machining+} [-on-]{+project that has+} a machine, and [-those-]{+before either the gaps+} of the {+part's +}material where [-the profile-]{+it+} has them.
@ C8 edit
~ A-UI-1 MUST show the part's size, the gap with its name and {+where it comes from, and +}the resulting [-size.-]{+size as a sum ("Ø10 + 0.2 per side = Ø10.4").+}

## Files

(none)
