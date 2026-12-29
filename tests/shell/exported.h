// What an export of bodies writes, for tests of what must not change it.
#pragma once

#include "export_job.h"
#include "project.h"

#include <QByteArray>
#include <QFile>
#include <QString>
#include <QTemporaryDir>

#include <atomic>

// The STL file of the bodies extrude-1 and extrude-2; empty when it was not made.
inline QByteArray exportedStl(Project &project) {
    using namespace Qt::StringLiterals;
    const QTemporaryDir folder;
    const std::atomic<bool> stop = false;
    auto report = makeExport(project.takeExport(exportRequest({u"extrude-1"_s, u"extrude-2"_s}, u"normal"_s)), stop);
    if (!report.made)
        return {};
    const auto end = writeExport(*report.made, {.project = u"box"_s, .format = u"stl"_s, .slicer = {}, .folder = folder.path(), .onePerBody = false, .names = {}},
                                 [](std::size_t, double) { return false; });
    QFile file(folder.filePath(end.files.value(0).name));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}
