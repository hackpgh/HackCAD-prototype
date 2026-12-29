**Requirement.** The board's rules come from the bit that will cut it. The width of the cut depends on the bit:

- V-bit: tip width + 2 × depth × tan(half the bit angle);
- end mill: its diameter.

The smallest clearance between traces is twice that width, but never under 0.4 mm, rounded up to the next 0.05 mm. The smallest trace width follows the same rule. New traces start at 0.6 mm, or at the smallest width when that is larger.

A 30° V-bit with a 0.1 mm tip, 0.1 mm deep, cuts 0.154 mm wide. The rules are then 0.6 mm traces with 0.4 mm clearance. A 60° bit with a 0.2 mm tip, 0.15 mm deep, cuts 0.373 mm wide, which gives 0.75 mm for both.

The member types the bit at the board: its kind, angle, tip width or diameter, and depth. The bits of the machine are not used yet, because HackCAD has no tool library until CAM is built.

Changing the bit or depth changes the rules. A width or clearance that was typed and that the new bit cannot make becomes the smallest one. Existing traces are not altered, but those that no longer fit are listed. A member can ask for more room, never for less. Without a bit the board uses 0.6 and 0.4 mm and says they are not checked. The panel shows where the numbers come from: "From the 30° V-bit at 0.1 mm".

**Rationale.** SRC-28#p13 gives 0.4 mm as the common minimum for hobby milling, 0.5 to 0.6 mm as safer, and "at least twice the bit width" for clearance. The handheld tutorial uses 0.6 and 0.4 mm with a 30° V-bit. The tip widths, depths and rounding are assumed.

**Verification.** Core tests compute both example bits and an end mill, and try values that are too small. A shell test changes the bit and reads the panel.
