// Files to import, and projects that something was imported into, for tests of the app.
#pragma once

#include "left_behind.h"

#include "hackcad/hc_api.h"

#include <QByteArray>
#include <QFile>
#include <QString>

#include <array>
#include <memory>

// A cube from 0 to `size` as an ASCII STL file.
inline QByteArray cubeStl(double size) {
    constexpr std::array<std::array<int, 3>, 12> SIDES{
        {{0, 2, 3}, {0, 3, 1}, {4, 5, 7}, {4, 7, 6}, {0, 1, 5}, {0, 5, 4}, {2, 6, 7}, {2, 7, 3}, {0, 4, 6}, {0, 6, 2}, {1, 3, 7}, {1, 7, 5}}};
    QByteArray text = "solid cube\n";
    for (const auto &side : SIDES) {
        text += "facet normal 0 0 0\nouter loop\n";
        for (const int corner : side) {
            text += "vertex";
            for (const int axis : {1, 2, 4})
                text += ' ' + QByteArray::number((corner & axis) != 0 ? size : 0.0);
            text += '\n';
        }
        text += "endloop\nendfacet\n";
    }
    return text + "endsolid cube\n";
}

inline bool putFile(const QString &path, const QByteArray &bytes) {
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
}

// Brings a sound file in as the dialog does, but without it and in this process.
inline bool bringIn(Project &project, const QString &path, bool asReference, double scale = 1) {
    hc_import *read = nullptr;
    if (hc_read_import(path.toUtf8().constData(), nullptr, nullptr, &read) != HC_OK)
        return false;
    const std::unique_ptr<hc_import, decltype(&hc_free_import)> owned(read, &hc_free_import);
    const char *args = nullptr;
    return hc_import_command(read, asReference ? 1 : 0, scale, &args) == HC_OK && runCommand(project, "import", args);
}
