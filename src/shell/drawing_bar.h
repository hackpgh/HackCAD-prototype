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

/** The tools of a drawing sheet that are built: Section, Detail, Dimension and Import model dims, which work while a sheet is
 *  open, and Export PDF. */
class DrawingBar : public QWidget {
    Q_OBJECT
public:
    explicit DrawingBar(QWidget *parent = nullptr);

    /** The tool whose button is down. */
    enum class Tool { None, Section, Detail, Dimension, HoleTable };

    /** Shows whether a sheet is open, which tool is on, and whether the sizes of the model are being placed. */
    void showTools(bool hasSheet, Tool on, bool isImporting);

    /** The tools for the command search; they can be used while `isOpen`. */
    QList<SearchEntry> searchEntries(bool isOpen) const;
    /** Does what one of these entries stands for; false when it is none of them. */
    bool use(const QString &entry);

signals:
    /** A tool was chosen; the same again means that it ends. */
    void toolWanted(Tool tool);
    /** Import model dims was chosen. */
    void importWanted();
    /** Export PDF was chosen. */
    void exportWanted();

private:
    /** Those that need a sheet; Export PDF is found with ExportMode. */
    QList<QAction *> sheetTools() const { return {m_section, m_detail, m_dimension, m_import, m_holes}; }

    QAction *m_section, *m_detail, *m_dimension, *m_import, *m_holes, *m_export;
};
