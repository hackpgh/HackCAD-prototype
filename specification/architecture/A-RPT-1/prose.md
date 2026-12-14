Lets a tester report a problem from inside the app. A pure function builds the report from a title, the tester's notes and a system block (app version and build, OS, graphics card and driver, active workspace); the preview shows exactly the text that will be sent (SRC-17#p8, SRC-29#p8).

Where the report goes is behind one interface. The first sink files a GitHub issue labelled `tester-report`, using the tester's own token; a relay on the space's NAS can replace it later without changing the form. The default repository is `hackpgh/HackCAD-prototype`, and the name is configuration.

The core has no network code. The sink prepares an HTTPS request and reads the reply; the shell supplies the connection and the token, which stays in the operating system's credential store (assumed split; it avoids adding an HTTP library to the core).
