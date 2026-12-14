**Requirement.** The tester's token is kept only in the system's credential store: Keychain, Credential Manager or the Secret Service. It never appears in a settings file, log, journal, report or message. If the computer has no credential store, the token is not stored and reports stay off. Help ▸ "Report a problem" is in the menu only while a token is stored, and appears or disappears without a restart. A new token is checked against the repository first and stored only if it works. If GitHub cannot be reached, it is stored unchecked only when the tester confirms. The form shows the complete report, the repository and the label, updated with each keystroke. The title and notes survive a failed send, a cancel and closing the form. The repository is entered as `owner/name`.

**Rationale.** Lab computers are shared, so a token in a file would be open to everyone (SRC-17#p8).

**Verification.** Qt Test with a fake credential store and server, and one manual check per system.
