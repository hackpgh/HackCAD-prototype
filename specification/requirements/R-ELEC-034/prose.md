**Requirement.** Export config writes a machine's own numbers as settings for its firmware. For each driven axis these are the steps per mm or per degree, the travel limits, and the pins for step, direction, enable and the limit switch. They come from the motors, belts and gears, the joints and the pin map.

The member chooses the firmware: FluidNC (`config.yaml`), Marlin (the matching lines for `Configuration.h`), or a custom script. A custom template is a text file with names in braces, such as `{x_steps_per_mm}`; an unknown name is refused with its line number.

For the camera slider at 1/16 microstepping the values are:

| Axis | Steps | Limits |
|---|---|---|
| Slide (20-tooth GT2 pulley) | 80 per mm | 0 to 500 mm |
| Pan (3 : 1 gears) | 26.667 per degree | −45° to 45° |

Numbers always use a decimal point. If an axis has no motor, limits or pins, the export names what is missing. The file is shown before it is saved.

**Rationale.** Copying these numbers by hand is where firmware and hardware drift apart (SRC-27#p24). Naming the firmware was missing in the first design (UF-20). The template syntax is assumed.

**Verification.** Core tests compare the slider's file with a stored one and parse it. A shell test changes the travel and exports again.
