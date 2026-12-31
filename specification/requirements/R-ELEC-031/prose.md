**Requirement.** The wiring list shows every connection that is a loose wire between modules, motors and switches: from which pin to which pin, on which net, and how long. Picking two pins adds a row and the connection; deleting the row removes both.

The length follows the route: along the faces of the body that both pins share, or straight, with 20 mm extra at each end for the connection. If one end moves, the longest distance over the whole travel counts. A member can type a length instead. A joint that slides without a limit has no longest place: it is taken as it stands and named. A part that is not in the model gives no length. The parts list adds 10% spare and rounds up to the next 10 mm: 420 mm is listed as 470 mm to cut.

In the model the wires are thin lines in the colour of their net. They can be hidden, and they are not exported. The list itself is written as `wiring-list.csv` by the export by process.

**Rationale.** One list means the firmware and the hardware agree (SRC-23#p12). The 10% spare is the tutorial's (SRC-27#p20). The routing rule, the 20 mm and the rounding are assumed: the sources only ask for "a route and a length".

**Verification.** Core tests measure fixed and moving ends. A shell test wires the toaster as in step 20.
