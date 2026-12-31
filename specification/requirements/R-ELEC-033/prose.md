**Requirement.** Connections can be pasted as text, one per line:

```text
# night light
U1 D9 -> R1 1
R1.2, D1 anode : LED_A
```

Each line names two pins and may end with a net name. Tabs, commas, "->", "→" and "to" all work between the pins, and capital letters do not matter. Before anything is added, HackCAD shows which lines work and why the others do not: "Line 3: no part called ESP23. Did you mean ESP32?" The good lines are then added together as one undo step. The text may come from anywhere, so it is limited to 64 KB, 1000 lines and 500 letters in a line.

The pin map can be saved as an Arduino header, `<project>_pins.h`, with one `#define` per pin in use. For the toaster that gives `LED_PIN 8`, `MOTOR_IN1 4` and `MOTOR_IN2 5`. Names come from the part and its signal and can be changed. Two equal names stop the export.

**Rationale.** On a bigger board clicking every pin takes too long (UF-76). The header means the code uses the same pin numbers as the model (SRC-24#p21). The text format is assumed; it accepts what people are likely to copy from a spreadsheet or a web page.

**Verification.** Core tests parse good and bad lines and compare the header with a stored file. A shell test pastes the night light's list.
