/**
 * @file
 * What the start screen knows of the files of the last projects: whether each is there and its picture, found beside the window so
 * that a slow or missing drive never holds the screen up (R-APP-015 C1, C2; SCR-SHELL-01 E6, S4).
 */
#pragma once

#include "latest_job.h"

#include <QHash>
#include <QImage>
#include <QObject>
#include <QString>
#include <QStringList>

#include <functional>
#include <map>
#include <memory>
#include <optional>

class QPushButton;
class QWidget;

/** What was found of a project's file. */
struct FileLook {
    bool found = false; ///< The file is there.
    QImage thumbnail;   ///< Its picture, as it was kept when it was saved; null when there is none.
    bool operator==(const FileLook &other) const { return found == other.found && thumbnail.cacheKey() == other.thumbnail.cacheKey(); }
};

/** Looks at a file and its picture, on a thread beside the window; it may take long, and should stop when the token says so. */
using FileLayer = std::function<FileLook(const QString &path, const JobToken &token)>;

/** The file in a folder that keeps the picture of a project; empty when there is no folder. */
QString thumbnailFile(const QString &folder, const QString &project);
/** Looks at a file on the disk, with the picture kept for it in a folder of pictures. */
FileLook lookAt(const QString &path, const QString &thumbnails);
/** Keeps a picture of a project (its canonical path), made smaller, for its row in the list; false when it can't be written. */
bool keepThumbnail(const QString &folder, const QString &project, const QImage &picture);

/**
 * Looks at each file of the list on a thread of its own, so that one slow file does not keep the others waiting. Until a file has
 * answered, what was found before stays; changed() tells when something is different.
 */
class RecentLooks : public QObject {
    Q_OBJECT
public:
    /** Looks at the disk, with the pictures in this folder. */
    explicit RecentLooks(const QString &thumbnails, QObject *parent = nullptr);
    ~RecentLooks() override;

    /** Looks some other way, such as through a test's slow drive. */
    void setLayer(FileLayer layer) { m_layer = std::move(layer); }
    /** Looks at these files again; what is no longer in the list is not handed over. */
    void look(const QStringList &paths);
    /** What was found of a file; nothing while it has not answered yet. */
    std::optional<FileLook> lookOf(const QString &path) const;
    /** Whether a file of the list has not answered yet. */
    bool isReading() const;

signals:
    /** Something found is different. */
    void changed();

private:
    /** A file to look at, and how. */
    struct Looking {
        QString path;
        FileLayer layer;
    };
    using Job = LatestJob<Looking, FileLook>;
    void take(const QString &path, FileLook found);

    FileLayer m_layer;
    QStringList m_paths;
    QHash<QString, FileLook> m_found;
    std::map<QString, std::unique_ptr<Job>> m_jobs; // last, so that they are destroyed first
};

/** The row of a project whose file is not there: grey, with a warning triangle, "File not found", "Locate…" and "Remove from list". */
QWidget *missingRow(const QString &name, const QString &folder, QPushButton *&locate, QPushButton *&forget);
