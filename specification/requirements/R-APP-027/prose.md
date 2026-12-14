**Requirement.** Every text a member sees comes from a translation catalogue whose source is English. The core sends message IDs with values, such as "fillet too large" with the radius and edge length, and the shell forms the sentence. Texts without a translation show in English. Community translations are files that can be added without building the app again. Plurals and word order are handled. The language never changes project data: parameter names, stored feature names and numbers in files stay as they are.

**Rationale.** English ships first, and translations come from the community (SRC-15#p58). That works only if no sentence is fixed in the code.

**Verification.** A generated test language, and a scan of the source.
