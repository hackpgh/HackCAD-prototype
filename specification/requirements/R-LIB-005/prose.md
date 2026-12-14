**Requirement.** A dragged part looks for partners: its named connectors are compared with holes, axes, flat faces and the connectors of other parts near the pointer (24 px; assumed). Matching several holes at once counts more than one, equal size and spacing more than mere closeness. The part jumps to the best match, and both sides light up in one colour. After the drop, a chip proposes the joint: "Fixed: flange on this face, shaft in this hole". Enter accepts, Tab shows the next option, Esc leaves the part where it is, not joined, and a second Esc removes it. An accepted part follows its host when that changes. Everything also works with typed coordinates and the keyboard. At this stage the joint always fastens; moving joints come with F-ASM-2.

**Rationale.** Members should be able to drop a motor near its place and be done (SRC-15#p37, SRC-16#p15).

**Verification.** Scripted drags.
