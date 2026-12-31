/**
 * @file
 * What was posted of a job, and which of its files are still there after a later post (R-CAM-023).
 */
#pragma once

#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

/** Whether two paths lead to the same file or folder. Unlike two QFileInfo, two that are not there are not the same for that. */
bool isSamePlace(const QString &one, const QString &other);

/** One file that HackCAD posted. */
struct PostedFile {
    QString key; ///< Of what it was made from.
    QString folder, name;
    bool isDryRun = false;

    QString path() const;
};

/** Files that were posted of a job (R-CAM-023 C14). */
struct PostedFiles {
    QString key; ///< Of what they were made from.
    QDateTime when;
    QString folder;
    QStringList names;
    bool isDryRun = false;
    QList<PostedFile> older; ///< Of the posts before, as far as they were not replaced.

    QJsonObject json() const;
    static PostedFiles from(const QJsonObject &read);

    /** All of them that a post of `names` to `folder` does not replace. A file that is gone is left out, but not when its folder is away, as with a card. */
    QList<PostedFile> besides(const QString &folder, const QStringList &names) const;
};
