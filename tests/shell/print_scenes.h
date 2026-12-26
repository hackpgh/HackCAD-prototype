// Projects for the Print features tool (SCR-MODEL-15), the same as those of tests/core/flex_test.cpp: a lever in a liner for a
// spring, two shells side by side for a living hinge, a box open at the top with a lid on it for a snap fit, a plate with a
// window for a diffuser and two shells one on the other for a lip. Each needs a project that has been created, in mm.
#pragma once

#include "left_behind.h"
#include "project.h"

#include <QByteArray>

namespace print_scenes {

inline QByteArray number(double value) { return QByteArray::number(value, 'g', 17); }

/** Draws blocks in a project: each a sketch and its extrude, numbered from 1 like the core numbers them. */
class Blocks {
public:
    explicit Blocks(Project &project) : m_project(project) {}

    /**
     * A block from (x, y) to (x + width, y + depth) in a sketch on the top plane at a height, `height` up; joined to a body (or cut
     * from it, with the operation `cut`), or a body of its own. Its extrude is the next extrude-n.
     */
    bool add(double x, double y, double width, double depth, double height, double offset = 0, const QByteArray &body = {},
             const QByteArray &operation = "join", const QByteArray &part = "part-1") {
        const auto corner = [](double u, double v) { return "[" + number(u) + "," + number(v) + "]"; };
        const QByteArray corners[] = {corner(x, y), corner(x + width, y), corner(x + width, y + depth), corner(x, y + depth)};
        QByteArray lines;
        for (int i = 0; i < 4; ++i)
            lines += QByteArray(i ? "," : "") + R"({"id":"line-)" + QByteArray::number(i + 1) + R"(","kind":"line","start":)" +
                     corners[i] + R"(,"end":)" + corners[(i + 1) % 4] + "}";
        if (!runCommand(m_project, "add_sketch", R"({"part":")" + part + R"(","attachment":{"plane":"top","offset":)" + number(offset) +
                                                     R"(},"entities":[)" + lines + R"(],"constraints":[]})"))
            return false;
        ++m_sketches;
        return runCommand(m_project, "add_extrude", R"({"part":")" + part + R"(","sketch":"sketch-)" + QByteArray::number(m_sketches) +
                                                        R"(","regions":["line-1+line-2+line-3+line-4"],"distance":)" + number(height) +
                                                        (body.isEmpty() ? QByteArray() : R"(,"operation":")" + operation + R"(","body":")" + body + "\"") +
                                                        "}");
    }

private:
    Project &m_project;
    int m_sketches = 0;
};

/** A printer with a slip fit of 0.2 mm, a print-in-place gap of 0.4 mm and a nozzle of 0.4 mm. */
inline bool printer(Project &project) {
    return runCommand(project, "set_printer", R"({"printer":{"id":"P1","name":"P1","values":{"slip":0.2,"hinge":0.4,"nozzle":0.4}}})");
}

/** A floor with two walls (extrude-1) and a lever between the walls `room` mm over the floor (extrude-4). */
inline bool linerAndLever(Project &project, double room) {
    Blocks blocks(project);
    return runCommand(project, "create_part", R"({"name":"Liner"})") && blocks.add(0, 0, 40, 20, 5) &&
           blocks.add(0, 0, 5, 20, 60, 5, "extrude-1") && blocks.add(35, 0, 5, 20, 60, 5, "extrude-1") &&
           blocks.add(5.4, 0, 29.2, 20, 5, 5 + room);
}

/** The face at the end of a block. */
inline QByteArray end(const QByteArray &extrude) {
    return R"({"feature":")" + extrude + R"(","path":")" + extrude + R"(/region(line-1,line-2,line-3,line-4)/end"})";
}

/** Two shells 60 x 40 x 20, open at the top, 2 mm apart along y: extrude-1 and extrude-2. */
inline bool twoShells(Project &project) {
    Blocks blocks(project);
    return runCommand(project, "create_part", R"({"name":"Case"})") && blocks.add(0, 0, 60, 40, 20) && blocks.add(0, 42, 60, 40, 20) &&
           runCommand(project, "add_shell", R"({"part":"part-1","body":"extrude-1","faces":[)" + end("extrude-1") + R"(],"wall":2})") &&
           runCommand(project, "add_shell", R"({"part":"part-1","body":"extrude-2","faces":[)" + end("extrude-2") + R"(],"wall":2})");
}

/** A box 40 x 60 x 20 open at the top with walls of 2 mm (extrude-1), and a lid of 2 mm on it (extrude-2). */
inline bool boxAndLid(Project &project) {
    Blocks blocks(project);
    return runCommand(project, "create_part", R"({"name":"Box"})") && blocks.add(0, 0, 40, 60, 20) &&
           runCommand(project, "add_shell", R"({"part":"part-1","body":"extrude-1","faces":[)" + end("extrude-1") + R"(],"wall":2})") &&
           blocks.add(0, 0, 40, 60, 2, 20);
}

/** A plate 60 x 40, 2 mm thick (extrude-1), with a window 30 x 18 from (15, 11) through it (extrude-2). */
inline bool windowPlate(Project &project) {
    Blocks blocks(project);
    return runCommand(project, "create_part", R"({"name":"Panel"})") && blocks.add(0, 0, 60, 40, 2) &&
           blocks.add(15, 11, 30, 18, 4, -1, "extrude-1", "cut");
}

/**
 * A lower shell 100 x 60 x 11 open at the top (extrude-1) and an upper one 15 high on it, open at the bottom (extrude-2), both with
 * walls of 2 mm: two halves split by hand.
 */
inline bool twoHalves(Project &project) {
    Blocks blocks(project);
    return runCommand(project, "create_part", R"({"name":"Enclosure"})") && blocks.add(0, 0, 100, 60, 11) &&
           blocks.add(0, 0, 100, 60, 15, 11) &&
           runCommand(project, "add_shell", R"({"part":"part-1","body":"extrude-1","faces":[)" + end("extrude-1") + R"(],"wall":2})") &&
           runCommand(project, "add_shell",
                      R"({"part":"part-1","body":"extrude-2","faces":[{"feature":"extrude-2","path":"extrude-2/region(line-1,line-2,line-3,line-4)/start"}],"wall":2})");
}

} // namespace print_scenes
