// The mill with its emergency stop, a battery and a cable to a carriage, as the tests of the safety checks and their pictures use them.
#pragma once

#include "circuit_parts.h"
#include "linked_parts.h"
#include "module_case.h"

#include <QList>
#include <QPair>

namespace safety_bench {

using namespace Qt::StringLiterals;

inline bool wire(Project &project, const QList<QPair<QString, QString>> &wires) {
    for (const auto &[from, to] : wires)
        if (!module_case::run(project, u"connect_wire"_s, {{u"from"_s, from}, {u"to"_s, to}}))
            return false;
    return true;
}

/** The mill, its supply, a relay in between and the controller; the emergency stop S1 is not connected yet. */
inline bool mill(Project &project) {
    double x = 0;
    for (const auto &part : {u"motor-supply-dc"_s, u"estop-button"_s, u"mill-motor"_s, u"esp32-devkitc-v4"_s, u"relay-module"_s}) {
        if (!circuit_parts::insert(project, part, x))
            return false;
        x += 200;
    }
    return wire(project, {{u"M1.2"_s, u"PS1.-"_s}, {u"PS1.+"_s, u"K1.COM"_s}, {u"K1.NO"_s, u"M1.1"_s}, {u"PS1.-"_s, u"U1.GND1"_s}});
}
/** The coil gets its current through the stop. */
inline bool stopBreaks(Project &project) { return wire(project, {{u"U1.5V"_s, u"S1.1"_s}, {u"S1.2"_s, u"K1.VDD"_s}, {u"K1.GND"_s, u"U1.GND2"_s}}); }
/** The stop is only between a pin and the ground, and a pin switches the relay. */
inline bool stopOnlyTells(Project &project) {
    return wire(project, {{u"U1.5V"_s, u"K1.VDD"_s}, {u"K1.GND"_s, u"U1.GND2"_s}, {u"K1.IN"_s, u"U1.GPIO5"_s}, {u"S1.1"_s, u"U1.GPIO4"_s}, {u"S1.2"_s, u"U1.GND3"_s}});
}

/** A carriage that slides 500 mm along a rail, an LED on each, and a wire between them. */
inline bool slide(Project &project) {
    const QByteArray size = R"("width":1000,"depth":20,"distance":20)";
    addBlock(project, 1, size);
    addBlock(project, 2, size);
    const auto lamp = [&](const char *part, double x) {
        QFile file(u"" HACKCAD_DATA "/library/led-red.json"_s);
        return file.open(QIODevice::ReadOnly) &&
               module_case::run(project, u"insert_part"_s, {{u"file"_s, QString::fromUtf8(file.readAll())}, {u"at"_s, module_case::at(x, 0, -30)}, {u"into"_s, QString::fromLatin1(part)}});
    };
    return linked_parts::put(project, 1, 0, 0, 0) && linked_parts::put(project, 2, 0, 0, 0) &&
           runCommand(project, "add_mate",
                      R"({"type":"slider","still":)" + linked_parts::edge("inst-1", 1, "line-1", "end") + R"(,"moving":)" + linked_parts::edge("inst-2", 2, "line-1", "end") +
                          R"(,"limits":{"travel":{"lowest":0,"highest":500}}})") &&
           lamp("part-1", 0) && lamp("part-2", 100) && wire(project, {{u"D1.1"_s, u"D2.1"_s}});
}

} // namespace safety_bench
