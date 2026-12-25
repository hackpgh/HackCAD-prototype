/**
 * @file
 * The toolbar of the Drawing workspace (SCR-DRAW-01 E4).
 */
#pragma once

#include "search_index.h"

#include <QList>
#include <QString>
#include <QWidget>

class QAction;

/** The tools of a drawing sheet that are built: Dimension and Import model dims. They work while a sheet is open. */
class DrawingBar : public QWidget {
    Q_OBJECT
public:
    explicit DrawingBar(QWidget *parent = nullptr);

    /** Shows whether a sheet is open, whether Dimension is on, and whether the sizes of the model are being placed. */
    void showTools(bool hasSheet, bool isDimensioning, bool isImporting);

    /** The tools for the command search; they can be used while `isOpen`. */
    QList<SearchEntry> searchEntries(bool isOpen) const;
    /** Does what one of these entries stands for; false when it is none of them. */
    bool use(const QString &entry);

signals:
    /** Dimension was chosen; the same again means that it ends. */
    void dimensionWanted();
    /** Import model dims was chosen. */
    void importWanted();

private:
    QAction *m_dimension, *m_import;
};
