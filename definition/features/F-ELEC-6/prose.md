**Problem.** When a project uses ready-made modules, the wiring lives in the member's head. The code, the parts list and the bench then disagree, and beginners do not know which pins are safe to use.

**Change.** HackCAD keeps a wiring list drawn from the project's netlist. Each connection has a route and a length, and the parts list adds 10% spare. Ready-made pin maps cover common setups, an analog part brings its converter along, and a list of pins can be pasted in.

The same numbers go out to the firmware. Pin names are exported as an Arduino header, and a machine's steps, limits and pins as settings for FluidNC, Marlin or a custom script.
