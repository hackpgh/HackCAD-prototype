**Requirement.** When a part is inserted with its mount, what it cuts and adds to the host is listed in the history as one named step that belongs to the host part.

- The rebuild engine must add the mount as one step in the host's history, named after the part, such as "Motor mount", holding its holes and its added shapes.
- The rebuild engine must let the step be edited, turned off, reordered and deleted like any other, without removing the inserted part.
- The rebuild engine must move the mount with the part, as long as both stay on the same host.
- The rebuild engine must turn the mount off and say so when the part is deleted, and must offer to delete a mount whose part is gone.
- The rebuild engine must mark the step as failed with a reason, and leave the host unchanged, when the mount no longer fits it.

**Rationale.** "Part + mount hides what was cut into the body" (UF-77, SRC-24#p26).

**Verification.** GoogleTest measures the host's volume; Qt Test is not needed beyond the history panel's own tests. Turning Motor mount off closes the shaft hole and removes the clip while the motor stays.
