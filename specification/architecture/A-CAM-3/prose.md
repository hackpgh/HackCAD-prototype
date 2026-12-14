Writes the G-code. Toolpaths become generic RS-274, which all the space's machines accept, through a template per controller dialect (SRC-15#p34, SRC-15#p55). G-code can break a machine or hurt someone, so this component is built to refuse: it posts nothing while the simulation is missing, out of date or shows an error, and nothing for a machine whose travel is unknown (SRC-15#p56).

Each file starts with a commented summary of tools, setups, stock and zero. A dry run raises Z so the machine cuts air; it is on by default for a member's first job on a machine.

Tool changes follow the machine profile. A machine that changes tools inside a job gets one file per setup (per side, for a board) with the changes inside it; a machine that cannot gets one file per tool. The post never writes a Z offset of its own across a change. The commands for a change are data in the machine's dialect template.
