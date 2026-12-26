// The mill stand of R-FAB-003: twelve boards to cut, a window to cut with the laser, three brackets to print, and a circuit.
#pragma once

#include "left_behind.h"
#include "project.h"

#include <QByteArray>
#include <QByteArrayList>

// Makes it in an empty project of the type woodworking; false when a command was refused.
inline bool makeMillStand(Project &project, const QByteArrayList &boards = QByteArrayList(12, "Board")) {
    bool ok = true;
    int count = 0;
    const auto add = [&](const QByteArray &name, const QByteArray &process, const char *width, const char *depth, const char *height) {
        const auto number = QByteArray::number(++count);
        ok = runCommand(project, "create_part", R"({"name":")" + name + "\"}") && ok;
        ok = runCommand(project, "add_extrude", R"({"part":"part-)" + number + R"(","width":")" + width + R"(","depth":")" + depth +
                                                    R"(","distance":")" + height + "\"}") && ok;
        if (process != "cut")
            ok = runCommand(project, "set_process", R"({"bodies":["extrude-)" + number + R"("],"process":")" + process + "\"}") && ok;
    };
    for (const auto &board : boards)
        add(board, "cut", "100", "60", "18");
    add("Window", "laser", "80", "50", "3.175");
    for (int i = 0; i < 3; ++i)
        add("Bracket", "print", "20", "20", "5");
    ok = runCommand(project, "use_stock", R"({"parts":["part-)" + QByteArray::number(boards.size() + 1) +
                                              R"("],"stock":{"id":"own-acrylic","name":"1/8 in acrylic","form":"sheet","values":{"thickness":3.175,"width":600,"length":1200}}})") && ok;
    ok = runCommand(project, "add_electronic_part", R"({"library":"resistor","prefix":"R","value":"220 ohm","pins":[{"number":"1"},{"number":"2"}]})") && ok;
    return project.waitForRebuild() && ok;
}
