---
id: R-ELEC-032.CR-1
target: R-ELEC-032
kind: correction
version: pending
date: 2026-12-30
issue: "#120"
summary: "As built: the wiring list and the pin map as views of the circuit, where the lengths and the abilities come from, lists of pins that fit in place of a click on the board, the limits of a pasted list, and what the circuit keeps of a loose wire and a name in code (#120)"
from: 3322babd75b5
to: 9ebe76da0f14
---

## Clauses

@ C1 edit
~ A-ELEC-1 MUST show for each pin of the chosen controller what it can do (digital in, digital out, analog in, [-I²C,-]{+I²C data, I²C clock,+} PWM, input only),{+ what to mind about it, both+} taken from the library [-part,-]{+part with the maker's paper as its source,+} and what it is connected to.
@ C2 edit
~ A-ELEC-1 MUST refuse an assignment to a pin that is in use or cannot do what the part needs, with the reason and the pins that [-fit.-]{+fit; a wire that is drawn between two pins (R-ELEC-031 C2) may join a pin in use, but not one that cannot do what is needed or must stay free.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** The pin map lists the controller's pins, what each can do (digital, analog, I²C, PWM, input only) and what it is connected to. A pin that is taken or cannot do the job is refused with the reason, and the pins that fit are offered.
+**Requirement.** The pin map lists the controller's pins, what each can do (digital, analog, I²C, PWM, input only) and what it is connected to. What a pin can do comes from the maker's papers of the board; what they do not say is left out. A pin that is taken or cannot do the job is refused with the reason, and the pins that fit are offered. A wire that a member draws from pin to pin may join a pin that is in use, for example a second LED on the same output.
 
```
