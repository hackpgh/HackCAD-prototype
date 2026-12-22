**Requirement.** Two bodies that lie side by side are joined by a thin strip that bends. The member gives thickness and gap; the defaults are 0.5 mm and 2 mm (assumed). The strip is rounded into both bodies so that it does not tear at the root, and it lies flat on the bed side when the bodies share a bottom. A strip thinner than the nozzle width is refused: "Thinnest this printer can make is 0.4 mm". The gap must be at least 3.2 times the thickness (assumed, about half a circle around the strip) so that the hinge can fold shut. The result is one body. The panel notes that PETG, PP or TPU last longer here than PLA.

**Rationale.** The limits depend on the printer, and a hinge that cannot fold is noticed only after printing (SRC-18#p33).

**Verification.** Measurements and refusals.

**As built (#136).** The step is `living_hinge` (`add_living_hinge`, `edit_living_hinge`). Too small a gap fails with "The gap must be at least … mm for the hinge to fold shut."; too thin a strip with "Thinnest this printer can make is … mm."

**Refused.** The panel shows the refusal of C3 and C4 as a red ghost and does not add the hinge (C6).
