**Requirement.** A library part comes into the project in one of three ways:

| Mode | For | Parts list | Exports |
|---|---|---|---|
| Reference | designing around it | no | no |
| Part | a part of the project | yes | yes, unless it is bought |
| Footprint | a real part that also cuts its holes into what it sits on | yes | only the holes in the host |

The member picks a size, types settings (a length can be `rail_len`), and chooses the mode; the suggestion comes from the part, otherwise it is Footprint for parts that have one. One line explains the mode. It can be changed later; the cut and the entries in the lists follow. Locked settings cannot be changed. Each insertion is one undo step.

**Rationale.** The three modes and their effect on lists and exports are fixed by SRC-15#p51. Members often wondered why a part was missing from the parts list, so the choice is explained where it is made.

**Verification.** Lists and exports for the three modes.
