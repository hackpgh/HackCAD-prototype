**Requirement.** Profiles are read from the app and then from the folder `profiles/` in the space's shared folder. A space file with the same ID replaces only the keys it contains, so a file that reorders the shelves changes nothing else. A file with a new ID adds a project type. Every file is checked. A faulty one is ignored as a whole, and the app names the file, the key and the reason. If the shared folder does not answer within 2 seconds (assumed), the built-in types are used. A project remembers its type and the built-in type that one was based on, so it opens on a computer without the space's files. Profiles are data and cannot run code.

**Rationale.** A space can adapt HackCAD to its shop (PT-3), and a typing mistake on the shared drive must not stop every lab computer.

**Verification.** GoogleTest with temporary folders.
