**Requirement.** A project has one netlist: the list of parts and of which pins are connected. It is created empty with the first board or breadboard, and every layout in the project uses it.

- A part has a designator, a library part, a value and pins. It also carries the ratings from its library part (logic voltage, pin current, forward voltage and current, inductive, polarity, voltage rating). A rating that is not known is stored as unknown.
- A net has a permanent ID, a name, a role (supply, ground or signal) and pins. A pin is on one net at most.
- New parts get the lowest free number with their prefix: R1, D1, S1, LDR1.
- A net with n pins counts as n − 1 connections.
- Joining two nets merges them when at most one has a given name. Joining two named nets, such as 5V and GND, is refused with both names, unless the member has said which name to keep. Nothing is changed by a refusal.
- Every change is one undoable command. Deleting a part takes its pins off their nets. A named net stays even when it is empty.

The night-light circuit is the standard test circuit of this area. Its parts are U1 (Arduino Nano), R1 (220 Ω), R2 (10 kΩ), D1 (red LED), S1 (button, modelled with two legs) and LDR1 (photoresistor). Its nets, in this order, are 5V {U1 5V, LDR1.1}, D2 {U1 D2, S1.1}, D9 {U1 D9, R1.1}, LED_A {R1.2, D1 anode}, A0 {U1 A0, LDR1.2, R2.1} and GND {U1 GND1, U1 GND2, D1 cathode, S1.2, R2.2}. That makes 1 + 1 + 1 + 1 + 2 + 4 = 10 connections.

**Rationale.** Board, breadboard and schematic can only agree if the connections live in one place (SRC-15#p45). A silent merge of 5V and GND would hide a short circuit. The sources do not list the night light's nets; this list is worked out from its text (10 connections on the board, 9 wires on the breadboard) and is assumed. A real 6 mm tactile switch has four legs; two are used here because the tutorial's 12 holes of 0.9 mm only add up that way.

**Verification.** Core tests load the night-light circuit, count it, merge nets, refuse the 5V to GND joint, and undo each step.

**Files.** The netlist and layouts are two optional keys of the project file, so projects from before the circuit existed open and save unchanged and fields of newer versions survive (C10). A netlist is read from an untrusted file, so its size is bounded and what breaks a rule is refused whole (C11).
