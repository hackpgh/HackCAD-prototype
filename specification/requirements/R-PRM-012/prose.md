**Requirement.** Any feature can have a condition: a yes/no parameter and the value it must have, such as magnets = yes. When it is met, the feature is built; when it is not, the model is built as if the feature were suppressed. Its settings are kept, so switching back gives exactly the same result.

A later feature that needs something from a switched-off one, such as a fillet on its edge, is not built either, and says why; that is not an error. A feature that was suppressed by hand stays off whatever the condition says. Only yes/no parameters can be conditions. If such a parameter is deleted, the feature is left on or suppressed, as it was at that moment.

**Rationale.** TU-4. SRC-25 step 11 makes magnet holes optional this way. Treating dependent features as "not built" instead of failed keeps a valid variant from looking broken.

**Verification.** The magnet holes are switched off and on again, and the volumes and the names of the faces are compared.

- TC-1 (GoogleTest): Eight magnet holes.
- TC-2 (GoogleTest): A feature that depends on it.
- TC-3 (GoogleTest): Suppressed by hand.
- TC-4 (GoogleTest): What can be a condition.
