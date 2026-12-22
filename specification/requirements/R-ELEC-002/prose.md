**Requirement.** The circuit can be saved as one JSON file for HackBench, the separate breadboard simulator. The file starts with `format` "hackcad-circuit" and `version` 1. It then holds:

- `parts`: designator, library ID, value, pins and ratings. An unknown rating is written as `null`, so the simulator can tell "not known" from "left out".
- `nets`: ID, name, role, and pins written as "U1.D9".
- `layouts`: each proto board with its type, size, where every pin sits, the wires (end holes, bends, style, colour, net), the solder bridges and the strip cuts.

The same circuit always gives the same bytes. A project without parts exports nothing and says so.

**Rationale.** HackBench shares HackCAD's model but not its code, so the file is the contract between them (SRC-28#p18). Reading a circuit made in HackBench is not part of version 1. The key names are assumed, since the sources only list the content.

**Verification.** Core tests export the night light, parse the JSON again, compare it with the netlist, and compare the bytes of two exports on all three platforms.

**Menu.** Until the breadboard view is built, the export sits in the File menu and the command search, only in electronics projects, and is grey with its reason while the circuit has no part (C7).
