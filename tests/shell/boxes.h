// Parts that are boxes at any place of a project, for tests in which one stands before another.
#pragma once

#include "left_behind.h"
#include "project.h"
#include "viewport_fixture.h"

#include <QByteArray>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <QWidget>

// Adds a part with one box from this corner. Every part of the project has to be made by this, as it counts them for the IDs.
inline bool addBox(Project &project, const QByteArray &name, const Vec3 &corner, const Vec3 &size) {
    const auto n = QByteArray::number(project.parts().size() + 1);
    const auto point = [&](double x, double y) { return "[" + QByteArray::number(corner.x + x * size.x) + "," + QByteArray::number(corner.y + y * size.y) + "]"; };
    const auto line = [&](const char *id, const QByteArray &from, const QByteArray &to) {
        return R"({"id":")" + QByteArray(id) + R"(","kind":"line","start":)" + from + R"(,"end":)" + to + "}";
    };
    const auto outline = line("line-1", point(0, 0), point(1, 0)) + "," + line("line-2", point(1, 0), point(1, 1)) + "," +
                         line("line-3", point(1, 1), point(0, 1)) + "," + line("line-4", point(0, 1), point(0, 0));
    if (!runCommand(project, "create_part", R"({"name":")" + name + "\"}") ||
        !runCommand(project, "add_sketch", R"({"part":"part-)" + n + R"(","attachment":{"plane":"top","offset":)" + QByteArray::number(corner.z) +
                                               R"(},"constraints":[],"entities":[)" + outline + "]}"))
        return false;
    const auto text = project.query(QStringLiteral("sketch"), R"({"sketch":"sketch-)" + n + "\"}");
    const auto region = QJsonDocument::fromJson(text.value_or(QByteArray())).object()[QLatin1StringView("regions")][0][QLatin1StringView("name")];
    return runCommand(project, "add_extrude", R"({"part":"part-)" + n + R"(","sketch":"sketch-)" + n + R"(","regions":[")" + region.toString().toUtf8() +
                                                  R"("],"distance":)" + QByteArray::number(size.z) + "}") &&
           project.waitForRebuild();
}

// Keeps a picture of a window for looking at, when HACKCAD_TEST_PICTURES names a folder for them.
inline void savePicture(QWidget &window, const QString &name) {
    const auto folder = qEnvironmentVariable("HACKCAD_TEST_PICTURES");
    if (folder.isEmpty())
        return;
    settleLayout();
    window.grab().save(folder + u'/' + name + QStringLiteral(".png"));
}
