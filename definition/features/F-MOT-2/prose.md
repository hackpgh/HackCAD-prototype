**Problem.** Each joint can work alone while the combination collides. Keyframes are unfamiliar to most members (SRC-27#p26), and a plot that is separate from the model is hard to read (SRC-24#p26).

**Change.** One click tests the full travel. Studies play the mechanism, plot it, and tie the plot to the model, with clashes and tight clearances reported by name.

**What it covers.**

- Free joints can be dragged by hand, and linked parts follow (AS-4, Should).
- A study runs one cycle of the input, or chosen joints over time, and plots any joint value (AS-4, TU-7, Should).
- A scrubber under the plot moves the model to that moment (UF-75, Should).
- One action tests every joint to both limits, then all together (UF-19, Should).
- Collisions are checked throughout, including reference envelopes, and small clearances are reported (TU-7, Should; SRC-27#p22, step 21).
- A study can be run again after a parameter changes (TU-7, Should).
- Buttons can be checked when pressed, not only at rest (UF-65, Could).

**Done when.**

- Testing full travel runs the slide from 0 to 500 mm, the pan from -45° to 45°, then both together, reports no collisions, and warns that the camera comes within 12 mm of the idler end (SRC-27#p22, step 21) (UC-1).
- One motor turn plots a 43° flap; after the rocker is shortened to 15 mm and the study run again it plots 51° (SRC-24#p18, step 17) (UC-2).
- Moving the scrubber moves the model to the same moment as the plot's cursor (SRC-24#p18, step 17) (UC-2).
- A mechanism that hits something stops at the first contact, names both parts and gives the time (SRC-16#p17) (UC-1).
- Pressing a button in the check moves its cap by its travel and reports whether it binds or fails to reach the switch (UC-3).
