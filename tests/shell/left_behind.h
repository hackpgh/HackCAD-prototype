// Recovery data as a crash leaves it, for tests of the app.
#pragma once

#include "project.h"
#include "waiting.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QHash>

// Runs a command with an ID of its own, and leaves the shapes to the thread of the core, as the window does.
inline bool sendCommand(Project &project, const QByteArray &type, const QByteArray &args) {
    static int last = 0;
    return project.execute("{\"schema\":1,\"id\":\"" + QByteArray::number(++last) + "\",\"type\":\"" + type +
                           "\",\"args\":" + args + "}");
}

// The same, and waits for the shapes.
inline bool runCommand(Project &project, const QByteArray &type, const QByteArray &args) {
    return sendCommand(project, type, args) && rebuilt(project);
}

// Makes a project, saves it when it gets a path, changes it and loses it.
inline bool leaveBehind(const Project::Recovery &recovery, const QString &path, int changes) {
    QHash<QString, QByteArray> files;
    {
        Project project(recovery);
        if (!path.isEmpty() && !(runCommand(project, "create_part", R"({"name":"Saved"})") && project.save(path)))
            return false;
        for (int i = 0; i < changes; ++i) {
            if (!runCommand(project, "create_part", R"({"name":"Unsaved"})"))
                return false;
        }
        for (QDirIterator at(recovery.folder, QDir::Files, QDirIterator::Subdirectories); at.hasNext();) {
            QFile file(at.next());
            // Windows lets nobody read the lock; it is empty anyway.
            if (file.open(QIODevice::ReadOnly) && file.fileName().endsWith(QLatin1String(".jsonl")))
                files[file.fileName()] = file.readAll();
        }
    } // closing it deletes the data of this project, and only of this one
    for (auto it = files.cbegin(); it != files.cend(); ++it) {
        const QFileInfo info(it.key());
        if (info.exists())
            continue;
        QDir().mkpath(info.path());
        QFile lock(info.path() + QStringLiteral("/lock")), journal(it.key());
        if (!lock.open(QIODevice::WriteOnly) || !journal.open(QIODevice::WriteOnly) || journal.write(it.value()) < 0)
            return false;
    }
    return !files.isEmpty();
}
