**Requirement.** A joint is one step that changes two parts; undoing it restores both.

- **Dado:** a groove in one part, as wide as the other part really is thick, 1/4 in deep. The other part gets 1/4 in longer and fills it.
- **Rabbet:** a step at the end of one part, as wide as the other part is thick and half its own thickness deep. The other part gets longer to fill it.
- **Box joint:** matching fingers along a corner. There are as many equal fingers as fit, always an odd number, with none narrower than the thinner part is thick.

All these sizes can be changed. A fit gap from 0 to 1/16 in can be added for a looser joint; it starts at 0. When the stock or a part changes, the joint is worked out again. Parts must meet (within 1/64 in), and at least 1/16 in of wood must remain below a groove. Two parts have one joint between them.

**Rationale.** Width from the real thickness is from SRC-23#p6. The depths, the finger rule and the limits are assumed, from common shop practice, and can be changed in the panel.

**As built (#76).** The step is `joint` (M-FEAT-1): it names both parts, the first with the groove, and the kind. It is worked out from both parts as they were before it, so neither half waits for the other. The parts may lie in different parts of the project; the step then stands in the later one. Sizes that follow from a thickness are not kept, so a stock that is measured again changes the joint. A dado in a thin part starts shallower than 1/4 in; a depth that was typed is refused instead. At a box joint the first part keeps the outer fingers and the slots are half the gap wider on each side. The view `joint_preview` gives the wood that is added and cut before the joint is made.

**Verification.** GoogleTest on volumes and contact.
