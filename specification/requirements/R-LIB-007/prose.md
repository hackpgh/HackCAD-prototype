**Requirement.** Parts come from three places: the built-in library, which nobody can change; the space's library, a folder on the shared network drive; and the member's own. Chips show and filter the origin. The network folder is read in the background; if it does not answer within 5 seconds (assumed), HackCAD goes on without it, shows the last known list as offline, and offers Retry. Projects keep working, because they hold copies of the parts they use. If a part on the shelf gets a new version, projects do not change by themselves; the member is offered the update. One faulty file does not hide the others. Files are written so that nobody can read a half-finished one.

**Rationale.** The space needs no server and no accounts, only a folder (SRC-15#p51). Network drives fail, and a class must not stop because of it.

**Verification.** A folder that disappears, answers slowly, and is written by two computers.
