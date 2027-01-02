The schematic shows the circuit with standard symbols, for checking against a datasheet or showing to someone. It is drawn from the netlist each time the circuit changes and is read-only in version 1 as far as connections go. Its symbols can be moved and turned, and they stay where they were put when the circuit changes.

As long as nothing was moved, the drawing is laid out anew with each change of the circuit: what feeds the controller stands on its left, what it drives on its right, supplies point up and grounds point down. Once a symbol was moved, all symbols keep their places, and a part that is added later gets a free place.

A supply and a ground are never drawn as long lines: every pin on them has its own mark with the name of the net, so that no line has to cross the page for them.
