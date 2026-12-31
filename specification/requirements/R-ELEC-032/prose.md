**Requirement.** The pin map lists the controller's pins, what each can do (digital, analog, I²C, PWM, input only) and what it is connected to. What a pin can do comes from the maker's papers of the board; what they do not say is left out. A pin that is taken or cannot do the job is refused with the reason, and the pins that fit are offered. A wire that a member draws from pin to pin may join a pin that is in use, for example a second LED on the same output.

Presets fill the map in one step:

- **2-axis stepper controller** connects an ESP32, two stepper drivers and two motors, with power and ground.
- **Emulator controls** connects a D-pad, ABXY, Start, Select and an analog stick to a Raspberry Pi.

Every pin can be changed afterwards. If a part that the preset needs is missing, it is named and nothing is changed.

A Raspberry Pi has no analog inputs. When an analog part such as a stick is connected to a controller without a free one, HackCAD adds a small ADC module, connects it over I²C, and says so in a note with Undo. The panel counts the connections still to route.

**Rationale.** Pin maps assume knowledge of GPIO, ADC and I²C that most members do not have (UF-18, SRC-19#p27).

**Verification.** Core tests apply both presets and check every pin's ability. A shell test does step 6 of the handheld.
