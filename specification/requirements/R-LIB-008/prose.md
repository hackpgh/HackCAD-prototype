**Requirement.** A part sent to the space library first waits in a folder for requests. Only its owner and the admin see it. The admin opens it, tries its settings, compares it with the earlier version, and approves it or returns it with a reason. Approved parts appear on the shelf for everyone. A part that does not build on the admin's computer cannot be approved. Who is an admin is decided by the network drive: whoever may write to the folder of approved parts. A space can switch approval off; parts then appear at once. A replaced version is kept.

**Rationale.** The sources differ here: the tutorial shows the part on the shelf at once (SRC-25#p17), the UX design has the admin approve it (SRC-16#p15). Approval protects a shelf that everyone relies on, and the switch serves small spaces. Using folder permissions avoids accounts and passwords in HackCAD (assumed).

**Verification.** Two accounts with different folder rights.

**As built.** The folders for requests and earlier versions are plain folders of the drive: whoever can read the drive can read them. HackCAD shows a request only to its owner and the admin; it does not hide the files. The owner of a request is the name of the computer account that sent it.
