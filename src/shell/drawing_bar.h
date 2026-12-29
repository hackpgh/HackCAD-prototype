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
class ToolStrip;

/** The tools of a drawing sheet that are built: Section, Detail, Dimension, Import model dims, Hole table, Finish symbol and
 *  Tolerance, which work while a sheet is open, and Export PDF. Turning template (DLG-WOOD-02) is there while the project has a turned part; the command search always has it. */
class DrawingBar : public QWidget {
    Q_OBJECT
public:
    explicit DrawingBar(QWidget *parent = nullptr);

    /** The tool whose button is down. */
    enum class Tool { None, Section, Detail, Dimension, HoleTable, Finish, Tolerance };

    /** Shows whether a sheet is open, which tool is on, and whether the sizes of the model are being placed. */
    void showTools(bool hasSheet, Tool on, bool isImporting, bool hasTurned);
    /** Shows Plan set or takes it away; a project has it when its type has the tool. */
    void showPlans(bool hasPlans);

    /** The tools for the command search; those of a sheet can be used while `isOpen`, the template while there `hasTurned` a part. */
    QList<SearchEntry> searchEntries(bool isOpen, bool hasTurned) const;
    /** Does what one of these entries stands for; false when it is none of them. */
    bool use(const QString &entry);

signals:
    /** A tool was chosen; the same again means that it ends. */
    void toolWanted(Tool tool);
    /** Import model dims was chosen. */
    void importWanted();
    /** Export PDF was chosen. */
    void exportWanted();
    /** Turning template was chosen. */
    void templateWanted();
    /** Plan set was chosen. */
    void plansWanted();

private:
    void showStrip();
    /** Those that need a sheet; Export PDF is found with ExportMode. */
    QList<QAction *> sheetTools() const { return {m_section, m_detail, m_dimension, m_import, m_holes, m_finish, m_tolerance}; }
    QList<QAction *> searchTools() const { return {m_section, m_detail, m_dimension, m_import, m_holes, m_finish, m_tolerance, m_template}; }

    QAction *m_section, *m_detail, *m_dimension, *m_import, *m_holes, *m_finish, *m_tolerance, *m_export, *m_template, *m_plans;
    ToolStrip *m_strip;
    bool m_hasPlans = false;    ///< Whether the button of the plans is there.
    bool m_hasTemplate = false; ///< Whether the button of the template is there.
};
