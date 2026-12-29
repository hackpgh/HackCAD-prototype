Loads everything a space can configure as data. A type profile sets the start templates, toolbar layout, units, library shelves, drawing template and export presets of a project type; there are four: Woodworking, 3D print, Electronics and Machining (SRC-15#p4-6, SRC-15#p45). A printer profile holds build volume, colour slots and clearance values. A machine profile holds travel, maximum feed and spindle speed, the tool-change method, probe and bitsetter support, and the G-code post (SRC-15#p55). The tool library lists the bits the space owns.

Profiles ship with the app. A space can override them from a shared folder, and a user from their own folder; the nearest one wins field by field. Version 1 ships the Prusa MK4, the Bambu P1S with AMS and the Shapeoko 3 XL. The space adds its other machines with the setup wizard; the Genmitsu waits until its controller is written (SRC-32).

A saw profile holds the kerf and whether parts keep their grain direction. A space's profile takes the place of the shipped one with the same ID as a whole, not field by field (#75). The same holds for a machine: a measured profile never keeps a value of the shipped one unseen (#90).

Cutting profiles, saws and printers are kept by their ID, and one loader puts their files into the list, layer by layer: a faulty file and a second file of a layer with the same ID are left out and reported with the reason, and an entry of a later layer takes the place of the one with its ID. The built-in files go through the same loader, where a fault is a fault of the build (#373).

Adding a project type or a machine is therefore a data file, not code.
