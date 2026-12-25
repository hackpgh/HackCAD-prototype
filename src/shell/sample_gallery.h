/**
 * @file
 * The sample gallery of the start screen (SCR-LIB-03, SCR-SHELL-01 E9): the built-in samples, those of the space and the member's
 * own, read beside the window so that a slow space folder never holds the start screen up (R-LIB-011 C4 to C6).
 */
#pragma once

#include "latest_job.h"

#include <QHash>
#include <QImage>
#include <QList>
#include <QString>
#include <QStringList>
#include <QWidget>

class FlowLayout;
class Picture;
class ProjectTypes;
class QButtonGroup;
class QLabel;
class QLineEdit;
class QPushButton;
class Settings;

/** Cards with a picture, the title, the owner and the type, a filter by type, and the details of the card chosen with "Start from this". */
class SampleGallery : public QWidget {
    Q_OBJECT
public:
    /** One sample, as `samples` in the schema has it. */
    struct Sample {
        QString id, title, description, owner, type, date, origin, state, reason, file, picture;
        QStringList includes;
        /** Tells it from every other card: a sample that waits may be a new version of one that shows, with the same ID. */
        QString key() const { return origin + QLatin1Char('/') + state + QLatin1Char('/') + id; }
    };

    /** A gallery of the types and the folders of the settings, which must live longer. */
    SampleGallery(ProjectTypes &types, Settings &settings, QWidget *parent = nullptr);
    ~SampleGallery() override;

    /** Reads the samples again, as when the start screen shows or the space folder is another one. */
    void read();
    /** Whether a reading or a change has not answered yet. */
    bool isReading() const { return m_reading.isRunning() || m_changing.isRunning(); }
    /** Whether the last reading reached the space folder, so that a sample can be published to it. */
    bool spaceReached() const { return m_shelf.state == QLatin1String("reached"); }

signals:
    /** The member wants a new project from a sample: a file to open, or for a built-in one the starter that builds it. */
    void sampleWanted(const QString &file, const QString &starter, const QString &title, const QString &type);

protected:
    void showEvent(QShowEvent *event) override;

private:
    /** What a reading found: the samples, the state of the space, and the pictures that are files. */
    struct Shelf {
        QList<Sample> samples;
        QString state;
        bool admin = false;
        QHash<QString, QImage> pictures; ///< By file.
    };
    /** Where the samples are read from. */
    struct Reading {
        QString space, member, who;
        bool operator==(const Reading &) const = default;
    };

    static Shelf readShelf(const Reading &reading, const JobToken &token);
    Reading reading() const;
    QWidget *makeDetails();
    void take(Shelf shelf);
    void showCards();
    void showFilter();
    void choose(const QString &key);
    void change(const QString &what);
    const Sample *sample(const QString &key) const;

    ProjectTypes &m_types;
    Settings &m_settings;
    Shelf m_shelf;
    QString m_type;   ///< That of the filter; empty for all.
    QString m_chosen; ///< The key of the card whose details show.
    QButtonGroup *m_filters;
    QLabel *m_offline, *m_empty, *m_problem;
    QWidget *m_cardPlace;
    FlowLayout *m_cards;
    QWidget *m_details, *m_review;
    Picture *m_picture;
    QLabel *m_title, *m_description, *m_owner, *m_includes, *m_state;
    QLineEdit *m_reason;
    QPushButton *m_start, *m_approve, *m_return;
    LatestJob<QByteArray, QString> m_changing; ///< A refusal, or empty.
    LatestJob<Reading, Shelf> m_reading;       // last, so that it ends first
};
