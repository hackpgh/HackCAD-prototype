// Four blocks with the same four holes, for the test and the pictures of linked sketches: "Hole pattern" is drawn on Plate and linked
// into the other three parts, and each part has its holes cut from its own.
#pragma once

#include "left_behind.h"
#include "project.h"

#include <QByteArray>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <QStringList>

namespace linked_holes {

// Four holes of 3 mm at the corners of a square of 31 mm from (-20, -20); the size `gap` is what sets how distant they are apart.
inline const QByteArray HOLES = R"([{"id":"circle-1","kind":"circle","center":[-20,-20],"radius":1.5},{"id":"circle-2","kind":"circle","center":[11,-20],"radius":1.5},
{"id":"circle-3","kind":"circle","center":[11,11],"radius":1.5},{"id":"circle-4","kind":"circle","center":[-20,11],"radius":1.5},
{"id":"line-1","kind":"line","start":[-20,-20],"end":[11,-20],"construction":true},{"id":"line-2","kind":"line","start":[-20,-20],"end":[-20,11],"construction":true}])";
inline const QByteArray RULES = R"([{"id":"lock","type":"lock","refs":[{"entity":"circle-1","at":"center"}],"locked":[-20,-20]},
{"id":"a","type":"coincident","refs":[{"entity":"circle-1","at":"center"},{"entity":"line-1","at":"start"}]},
{"id":"b","type":"coincident","refs":[{"entity":"circle-1","at":"center"},{"entity":"line-2","at":"start"}]},
{"id":"c","type":"coincident","refs":[{"entity":"circle-2","at":"center"},{"entity":"line-1","at":"end"}]},
{"id":"d","type":"coincident","refs":[{"entity":"circle-4","at":"center"},{"entity":"line-2","at":"end"}]},
{"id":"e","type":"horizontal","refs":[{"entity":"line-1"}]},{"id":"f","type":"vertical","refs":[{"entity":"line-2"}]},
{"id":"g","type":"equal","refs":[{"entity":"line-1"},{"entity":"line-2"}]},
{"id":"h","type":"horizontal","refs":[{"entity":"circle-4","at":"center"},{"entity":"circle-3","at":"center"}]},
{"id":"i","type":"vertical","refs":[{"entity":"circle-2","at":"center"},{"entity":"circle-3","at":"center"}]},
{"id":"gap","type":"length","refs":[{"entity":"line-1"}],"value":31}])";

inline QByteArray quoted(const QString &text) { return '"' + text.toUtf8() + '"'; }

/** Plate, Bracket, Cover and Lid, blocks of 60 x 60 x 5 mm. */
struct Blocks {
    QString source;
    QStringList parts, blocks, instances;

    /** Makes the parts in an open project; false when the core refused one of them. */
    bool make(Project &project) {
        for (const auto *name : {"Plate", "Bracket", "Cover", "Lid"}) {
            if (!runCommand(project, "create_part", R"({"name":")" + QByteArray(name) + R"("})"))
                return false;
            parts << project.parts().last().id;
            if (!runCommand(project, "add_extrude", R"({"part":)" + quoted(parts.last()) + R"(,"width":60,"depth":60,"distance":5})"))
                return false;
            blocks << newest(project, parts.last());
        }
        if (!runCommand(project, "add_sketch",
                        R"({"part":)" + quoted(parts[0]) + R"(,"attachment":)" + top(0) + R"(,"entities":)" + HOLES + R"(,"constraints":)" + RULES + "}"))
            return false;
        source = newest(project, parts[0]);
        if (!runCommand(project, "rename_feature", R"({"feature":)" + quoted(source) + R"(,"name":"Hole pattern"})") || !cut(project, parts[0], source))
            return false;
        for (int i = 1; i < 4; ++i) {
            if (!runCommand(project, "copy_sketch",
                            R"({"linked":true,"from":)" + quoted(source) + R"(,"part":)" + quoted(parts[i]) + R"(,"attachment":)" + top(i) +
                                R"(,"anchor":{"kind":"centre","entity":"circle-1"},"position":[-20,-20]})"))
                return false;
            instances << newest(project, parts[i]);
            if (!cut(project, parts[i], instances.last()))
                return false;
        }
        return true;
    }
    /** Makes the source impossible to solve: its spacing divides by a parameter that becomes 0. Before that it is 31 mm, as it was. */
    bool tieToWays(Project &project) const {
        return runCommand(project, "add_parameter", R"({"name":"ways","formula":"4"})") &&
               runCommand(project, "change_rule", R"({"feature":)" + quoted(source) + R"(,"rule":"gap","value":"124 mm / ways"})");
    }
    static bool breakWays(Project &project) {
        const auto all = QJsonDocument::fromJson(project.query(QStringLiteral("parameters")).value_or(QByteArray())).object()[QStringLiteral("parameters")].toArray();
        for (const auto &one : all)
            if (one[QStringLiteral("name")].toString() == QStringLiteral("ways"))
                return runCommand(project, "edit_parameter", R"({"parameter":)" + quoted(one[QStringLiteral("id")].toString()) + R"(,"formula":"0"})");
        return false;
    }
    static QString newest(const Project &project, const QString &part) {
        for (const auto &one : project.parts())
            if (one.id == part)
                return one.features.last().id;
        return {};
    }
    QByteArray top(int i) const {
        return R"({"face":{"feature":)" + quoted(blocks[i]) + R"(,"path":)" + quoted(blocks[i] + QStringLiteral("/region(line-1,line-2,line-3,line-4)/end")) + "}}";
    }
    static bool cut(Project &project, const QString &part, const QString &sketch) {
        return runCommand(project, "add_extrude",
                   R"({"part":)" + quoted(part) + R"(,"sketch":)" + quoted(sketch) +
                       R"(,"regions":["circle-1","circle-2","circle-3","circle-4"],"distance":5,"reverse":true,"operation":"cut"})");
    }
};

} // namespace linked_holes
