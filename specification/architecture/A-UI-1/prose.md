The desktop app people see: one window with the workspace tabs, toolbar, model tree, library rail, properties panel, history bar, hint bar and status bar, all standard Qt 6 widgets around the viewport (SRC-16#p3-5, SRC-17#p6). It decides how things look and which command a click sends. It decides nothing about geometry, parameters or files.

The shell is thin on purpose. Every rule lives in the core, so that an iPad app or a different toolkit costs only user-interface work, and so that tests of the rules need no window (SRC-17#p7). What the shell shows comes from events and queries; which tools, shelves and units it offers comes from the type profile.

Things that belong to the operating system also live here: file dialogs, the credential store, the network connection used to send a problem report, key bindings, and display scaling. All text the user reads goes through Qt's translation system, and every control has an object name, which the acceptance scripts use to find it.
