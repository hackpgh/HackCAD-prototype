/**
 * @file
 * The library rail of the left side (SCR-SHELL-02.E6, SCR-LIB-01): search, shelves, part cards and the details of a part.
 */
#pragma once

#include "latest_job.h"
#include "library_details.h"
#include "library_parts.h"

#include <QHash>
#include <QImage>
#include <QWidget>

#include <memory>

class Project;
class ProjectTypes;
class QLabel;
class QLineEdit;
class QListWidget;
class QStackedWidget;
class QTreeWidget;
class Settings;

/**
 * Reads the library beside the window, and again when the space folder changes. The shelves are those of the project type and
 * its tool sets, with "All shelves" at the end (R-LIB-002 C1); the search covers every shelf (C2, C3). Pictures of the parts
 * are drawn beside the window too, one at a time, and kept.
 */
class LibraryRail : public QWidget {
    Q_OBJECT
public:
    /** Everything given must live longer. */
    LibraryRail(const Project &project, const ProjectTypes &types, const Settings &settings, QWidget *parent = nullptr);

    /** Lists the shelves of the project type and its tool sets, and of this tool set when it is not one of them. */
    void showShelves(const QString &toolSet);
    /** Whether the library is still being read. */
    bool isReading() const { return m_reading.isRunning(); }
    /** Whether a picture that the rail shows is still being drawn. */
    bool isDrawing() const { return m_drawing.isRunning(); }
    /** The library as read last; null while it is read for the first time. */
    const std::shared_ptr<const LibraryParts> &parts() const { return m_parts; }

signals:
    /** "Import STEP" was chosen where a search found nothing. */
    void importWanted();
    /** Insert was clicked on the details of a part. */
    void insertWanted(const LibraryInsertion &insertion);
    /** The library was read. */
    void read();

private:
    /** Where the library is read from. */
    struct Folders {
        QString space, member;
        bool operator==(const Folders &) const = default;
    };
    /** A picture to draw: a part in a size. */
    struct Wanted {
        std::shared_ptr<const LibraryParts> parts;
        QString id, size, key;
        QSize pixels;
        QColor colour;
    };

    QWidget *makeListPage();
    void readLibrary();
    void take(std::shared_ptr<const LibraryParts> parts);
    void showResults();
    void showProblems();
    void openPart(const QString &id);
    void wantPictures();
    QString pictureKey(const QString &id, const QString &size, QSize pixels) const;
    QStringList shownShelves() const;
    QString shelfName(const QString &id) const;
    Folders folders() const;

    const Project &m_project;
    const ProjectTypes &m_types;
    const Settings &m_settings;
    std::shared_ptr<const LibraryParts> m_parts;
    QHash<QString, QImage> m_pictures;
    QLineEdit *m_search;
    QTreeWidget *m_shelves;
    QStackedWidget *m_pages;
    QListWidget *m_results;
    QLabel *m_note, *m_noMatchText, *m_problems;
    QWidget *m_noMatch, *m_emptyShelf;
    LibraryDetails *m_details;
    LatestJob<Wanted, QImage> m_drawing;  // after what it shows
    LatestJob<Folders, std::shared_ptr<const LibraryParts>> m_reading;
};
