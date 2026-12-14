/**
 * @file
 * Compares a window with the clauses of its screen (R-APP-915 C4-C6). The clauses are in screens/clauses.json, a copy of
 * the design made by tools/screen_clauses.py; what is built is in screens/built.json.
 */
#pragma once

#include <QImage>
#include <QJsonObject>
#include <QList>
#include <QStringList>
#include <QWidget>

/** A screen or dialog: what the design says and how much of it is built. */
struct Screen {
    QString id, title;
    /** The text of each E clause, by label. */
    QJsonObject clauses;
    /** The clauses whose element exists only in another state than the mockup's. */
    QStringList notInMockup;
    /** The clauses that are built, by label, with the options that built.json may give. */
    QJsonObject built;

    /** The states to open the screen in: the mockup's, which is the empty text, and those that built.json names. */
    QStringList states() const;
};

/** What a check found. */
struct Findings {
    /** Each names a screen and a clause. None means that the window is right. */
    QStringList failures;
    /** What was checked, what was not, and what is not built yet. */
    QStringList report;
};

/** Reads the screens of a folder with the two files. Puts what is wrong with these in `failures`. */
QList<Screen> readScreens(const QString &folder, QStringList &failures);

/** Looks in a window, opened in the given state, for every clause that is built. */
Findings checkScreen(const Screen &screen, const QWidget &window, const QString &state = {});

/** Shows a window at the size of its mockup, 1440 x 900, or a dialog or panel at its natural size, and takes its picture. */
QImage takePicture(QWidget &window, QSize size = {1440, 900});
