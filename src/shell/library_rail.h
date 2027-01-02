/**
 * @file
 * The library rail of the left side (SCR-SHELL-02.E6, SCR-LIB-01): search, shelves, part cards and the details of a part.
 */
#pragma once

#include "latest_job.h"
#include "library_details.h"
#include "library_parts.h"
#include "library_review.h"

#include <hackcad/hc_api.h>

#include <QHash>
#include <QImage>
#include <QJsonObject>
#include <QList>
#include <QPair>
#include <QPointer>
#include <QWidget>

#include <functional>
#include <memory>

class Project;
class ProjectTypes;
class QLabel;
class QLineEdit;
class QListWidget;
class QStackedWidget;
class QPushButton;
class SentenceButton;
class QTreeWidget;
class LibrarySpace;
class Settings;
class MetalShelf;
class SteadyScrollArea;
class StockCards;
class StockLibrary;

/**
 * Reads the library beside the window, and again when the space folder changes: first with the local copy of the space library,
 * then with the space folder, which may take up to 5 s (R-LIB-007 C4, C5). The shelves are those of the project type and
 * its tool sets, with "All shelves" at the end (R-LIB-002 C1); the search covers every shelf (C2, C3). Pictures of the parts
 * are drawn beside the window too, one at a time, and kept.
 */
class LibraryRail : public QWidget {
    Q_OBJECT
public:
    /** Everything given must live longer. */
    LibraryRail(Project &project, const ProjectTypes &types, const Settings &settings, QWidget *parent = nullptr);

    /** The sketch that is open, for which the details offer the shape of the part (R-LIB-019 C1); empty for none. */
    void setSketch(const QString &sketch) { m_details->setSketch(sketch); }
    /** Lists the shelves of the project type and its tool sets, and of this tool set when it is not one of them. */
    void showShelves(const QString &toolSet);
    /**
     * Chooses this shelf and empties the search, as somebody would do it; "All shelves" when it is not listed. The metal stock opens in
     * every project, with these words to look for.
     */
    void openShelf(const QString &shelf, const QString &words = {});
    /** Whether the library is still being read, or the space library changed. */
    bool isReading() const;
    /** Reads the library again. */
    void readLibrary();
    /**
     * Changes the space library beside the window (R-LIB-008, R-LIB-009, R-LIB-010), then reads the library again; a refusal is
     * shown on the rail. A suggestion taken over is written as a project in the member's folder, which is then wanted open.
     */
    void changeSpace(QJsonObject change);
    /** The shelves listed, as ID and name, without "All shelves". */
    QList<QPair<QString, QString>> shelves() const;
    /** The shelf chosen; empty for none or "All shelves". */
    QString shelf() const;
    /** The review of requests, while it is open (DLG-LIB-04); null otherwise. */
    LibraryReview *review() const { return m_review; }
    /** Whether a picture that the rail shows is still being drawn. */
    bool isDrawing() const { return m_drawing.isRunning(); }
    /** The details of a part, which are there also while the list shows. */
    LibraryDetails &details() const { return *m_details; }
    /** The library as read last; null while it is read for the first time. */
    const std::shared_ptr<const LibraryParts> &parts() const { return m_parts; }
    /** The lumber and sheet goods of the library (R-WOOD-001). */
    StockLibrary &stocks() const { return *m_stocks; }
    /** Their cards, on the shelves Lumber and Sheet goods (SCR-WOOD-01 E1). */
    StockCards &stockCards() const { return *m_stockCards; }
    /** The metal stock, on a shelf of its own kind (SCR-MACH-01). */
    MetalShelf &metalShelf() const { return *m_metalShelf; }

    /** Takes a part that is to be inserted, for as long as it gives true; the model gets it otherwise. */
    using Taker = std::function<bool(const LibraryInsertion &insertion)>;
    /** Who is asked first when Insert is clicked, such as the drawing of a circuit board. */
    void setTaker(Taker taker) { m_taker = std::move(taker); }
    /** Whether the taker took it. */
    bool isTaken(const LibraryInsertion &insertion) const { return m_taker && m_taker(insertion); }

signals:
    /** "Import STEP" was chosen where a search found nothing. */
    void importWanted();
    /** Insert was clicked on the details of a part. */
    void insertWanted(const LibraryInsertion &insertion);
    /** Add to this sketch or Show as reference was clicked on the details of a part, while a sketch is open. */
    void shapeWanted(const PartShape &shape, OverlayUse use);
    /** The library was read. */
    void read();
    /** A change of the space library was made, or refused with the reason; `answer` is `space_library_answer` in the schema. */
    void spaceChanged(const QJsonObject &change, const QString &refusal, const QJsonObject &answer);
    /** "Publish a part to this shelf" was clicked (DLG-LIB-01.I1). */
    void publishWanted();
    /** "Measure from my plate" was clicked on the shelf of the router bases (SCR-LIB-01.E7). */
    void measureWanted();
    /** "Measure my display" was clicked on the shelf of the boards (SCR-LIB-01.E7, DLG-ELEC-08.I1). */
    void measureDisplayWanted();
    /** A project file to open: the changed copy of a suggestion that was taken over (DLG-LIB-04 E5). */
    void projectWanted(const QString &path);

private:
    /** A picture to draw: a part in a size. */
    struct Wanted {
        std::shared_ptr<const LibraryParts> parts;
        QString id, size, key;
        QSize pixels;
        QColor colour;
    };

    QWidget *makeListPage();
    void openReview();
    void take(std::shared_ptr<const LibraryParts> parts);
    void showResults();
    bool showStocks(const QString &text, const QString &shelf);
    void showProblems();
    void openPart(const QString &id);
    void wantPictures();
    QString pictureKey(const QString &id, const QString &size, QSize pixels) const;
    QStringList shownShelves() const;
    QString shelfName(const QString &id) const;
    /** What a change gave: the reason it was refused, or the answer. */
    struct Changed {
        QString refusal;
        QJsonObject answer;
    };
    /** A change to make, with the part of the project that is the changed copy of a suggestion, taken to be built beside the window. */
    struct Change {
        QJsonObject change;
        std::shared_ptr<hc_apart> copy;
    };
    static Changed make(Change change, const JobToken &token);
    void start(QJsonObject change, std::shared_ptr<hc_apart> copy);
    void changed(const QJsonObject &change, const Changed &result);
    void suggest(const QString &id, const QString &text, const QString &copyPart);
    LibraryParts::Reading reading(bool trySpace) const;

    Project &m_project;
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
    SentenceButton *m_measure, *m_measureDisplay;
    LibraryDetails *m_details;
    LibrarySpace *m_space;
    StockLibrary *m_stocks;
    StockCards *m_stockCards;
    SteadyScrollArea *m_metalPlace;
    MetalShelf *m_metalShelf;
    Taker m_taker;
    SentenceButton *m_metals;    ///< How many metal sizes there are here, and the way to them.
    bool m_opensMetal = false; ///< Whether the metal stock was opened where the project has no shelf for it.
    QLabel *m_refusal; ///< Why the last change of the space library was refused.
    QPointer<LibraryReview> m_review;
    LatestJob<Wanted, QImage> m_drawing;  // after what it shows
    LatestJob<LibraryParts::Reading, std::shared_ptr<const LibraryParts>> m_reading;
    LatestJob<Change, Changed> m_changing; ///< A change of the space library, and what it gave.
};
