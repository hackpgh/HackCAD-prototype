**Requirement.** An emergency stop must cut motor power itself, or through a relay whose coil it interrupts. It must work even if the controller has crashed. Design check follows the wiring from each motor supply to each motor:

- **Passes** when every path goes through the E-stop, or through a relay that drops out when the E-stop is pressed.
- **Error** when the E-stop only tells a controller pin, when a controller pin drives the relay without passing the E-stop, or when one motor's supply goes around it. The motor is named.
- **Warning** when the E-stop is not connected at all.

Design check lists all findings of the electronics area in one panel, each with a level and one sentence. After any change the list is marked as out of date.

**Rationale.** A software-only emergency stop fails exactly when it is needed. This is a Must because a member can be hurt (UF-01, SRC-23#p12).

**Verification.** Core tests build the safe and unsafe circuits. A shell test does step 11 of the mill stand.
