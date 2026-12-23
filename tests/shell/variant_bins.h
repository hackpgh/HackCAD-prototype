// The four bins of SRC-25 (R-PRM-014 TC-1) in a project of the app: Screws, Bits, Drivers and Tools, with the model at Bits.
#pragma once

#include "left_behind.h"
#include "parameters.h"
#include "project.h"

#include <QByteArray>
#include <QList>
#include <QString>

#include <utility>

// The ID of a parameter of the project by its name; empty when there is none.
inline QString parameterId(const Project &project, const QString &name) {
    for (const auto &one : readParameters(project))
        if (one.name == name)
            return one.id;
    return {};
}

struct BinsWith {
    bool wall = false;      // a wall that hollows the bin, as a column of the table too
    bool baseplate = false; // the part Baseplate, plate_x by plate_y cells, which is not varied
    bool fifth = false;     // a fifth row, Thick, whose wall of 25 mm the shell cannot make (R-PRM-015 TC-4)
};

// The bin of SRC-25, units_x by units_y cells and units_h units high, with the columns and rows of the four bins.
inline bool makeBins(Project &project, BinsWith with = {}) {
    bool ok = true;
    const auto add = [&](const QByteArray &name, const QByteArray &formula, const QByteArray &kind) {
        ok = runCommand(project, "add_parameter", R"({"name":")" + name + R"(","formula":")" + formula + R"(","kind":")" + kind + "\"}") && ok;
    };
    const auto idOf = [&](const QByteArray &name) { return parameterId(project, QString::fromLatin1(name)).toLatin1(); };
    add("units_x", "2", "number");
    add("units_y", "1", "number");
    add("units_h", "3", "number");
    add("dividers", "1", "number");
    add("magnets", "yes", "yes_no");
    if (with.wall)
        add("wall", "1.2", "length");
    ok = runCommand(project, "create_part", R"({"name":"Bin"})") && ok;
    ok = runCommand(project, "add_extrude", R"({"part":"part-1","width":"units_x * 42 - 0.5","depth":"units_y * 42 - 0.5","distance":"units_h * 7"})") && ok;
    if (with.wall)
        ok = runCommand(project, "add_shell", R"({"part":"part-1","body":"extrude-1","wall":"wall"})") && ok;
    QList<QByteArray> columns{"units_x", "units_y", "units_h", "dividers", "magnets"};
    if (with.wall)
        columns << "wall";
    for (const auto &name : std::as_const(columns))
        ok = runCommand(project, "vary_parameter", R"({"parameter":")" + idOf(name) + R"(","vary":true})") && ok;
    const auto row = [&](const QByteArray &name, int quantity, const QList<QByteArray> &sizes, const QByteArray &wall = "1.2") {
        QByteArray values;
        for (int i = 0; i < 4; ++i)
            values += (i ? "," : "") + ("\"" + idOf(columns[i]) + "\":\"" + sizes[i] + "\"");
        if (with.wall)
            values += ",\"" + idOf("wall") + "\":\"" + wall + "\"";
        ok = runCommand(project, "add_variant",
                        R"({"name":")" + name + R"(","quantity":)" + QByteArray::number(quantity) + R"(,"values":{)" + values + "}}") && ok;
    };
    row("Screws", 2, {"1", "1", "3", "0"});
    row("Bits", 2, {"2", "1", "3", "1"});
    row("Drivers", 1, {"3", "1", "6", "0"});
    row("Tools", 1, {"3", "2", "6", "2"});
    if (with.fifth)
        row("Thick", 1, {"1", "2", "3", "0"}, "25");
    if (with.baseplate) {
        add("plate_x", "3", "number");
        add("plate_y", "2", "number");
        ok = runCommand(project, "create_part", R"({"name":"Baseplate"})") && ok;
        ok = runCommand(project, "add_extrude", R"({"part":"part-2","width":"plate_x * 42","depth":"plate_y * 42","distance":"5"})") && ok;
    }
    return ok;
}
