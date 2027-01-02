/**
 * @file
 * Reading a depth picture for a relief, beside the window (R-CAM-031).
 */
#pragma once

#include "latest_job.h"

#include <QImage>
#include <QJsonObject>
#include <QMimeData>
#include <QString>
#include <QStringList>

#include <functional>

/** What was read from a picture, or why it was not. */
struct DepthPicture {
    QString name;       ///< Of the file, without its folder; empty for one that is in the project or comes from a model.
    QString kept;       ///< `depths` of the command `add_carved_relief`: the project keeps it and never reads the file again.
    QJsonObject report; ///< `depth_report` in the schema.
    QImage thumbnail;       ///< To show in the panel, white high.
    QString problem;    ///< Why it cannot be used, with what to do; empty when it can.
};

/**
 * Reads one picture at a time on a thread of its own; one asked for later takes the place of the one before. The core reads PNG and TIFF
 * with all their bits; JPEG is unpacked here, by Qt or by the system, where one of them can.
 */
class DepthPictureFile {
public:
    /** @param done takes what was read, on the window's thread */
    explicit DepthPictureFile(std::function<void(const DepthPicture &)> done);

    /** Reads this file. */
    void read(const QString &path);
    /** Reads what the project or a model gave: `depths` of a command. */
    void open(const QString &kept);
    /** Forgets what is being read. */
    void cancel() { m_job.cancel(); }
    bool isReading() const { return m_job.isRunning(); }

    /** The pictures among the files that are dragged from another program, by the ends of their names. */
    static QStringList filesIn(const QMimeData &data);
    /** For the question which file. */
    static QString filter();
    /** A depth picture as a PNG file with 16 bits (R-CAM-032 C7); empty when `kept` is none. */
    static QByteArray pngOf(const QString &kept);

private:
    /** One of both. */
    struct Wanted {
        QString path, kept;
    };
    static DepthPicture readFile(const QString &path, const JobToken &token);

    LatestJob<Wanted, DepthPicture> m_job;
};
