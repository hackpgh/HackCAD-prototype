/**
 * @file
 * The bed check in the status bar and on the model (R-PRT-003 C4 to C7, SCR-PRINT-01.E6, SCR-SHELL-04.E5).
 */
#pragma once

#include "view_layer.h"
#include "workspace_mode.h"

#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QWidget>

class ClickLabel;
class Project;
class QLabel;
class QPushButton;
class Selection;
class Settings;
class ToolRegister;
class Viewport;
class WorkspaceSwitch;

/**
 * Says in the status bar whether every body fits on the bed of the project's printer: "fits the Prusa MK4 (250 × 210)" in green with a
 * check mark, or "Baseplate is 44 mm too wide" in red with a warning sign, then "fits if turned" when another way up would fit; without a
 * printer "Pick a printer to check the bed". The core checks (the view `bed_check`); this asks again after every change that is on the
 * screen, and outlines in red the bodies that do not fit. With a result that does not fit come "Split for printing", which starts the
 * Split tool on the first such body, and "Orient", which compares the ways it can lie on the Print tab (orientWanted()).
 *
 * It is there in projects based on 3D printing, on the Model and the Print tab. A click on the line, or "Printer" in the search, opens the
 * printer picker (DLG-PRINT-01).
 */
class BedLine : public QObject, public ViewLayer, public WorkspaceMode {
    Q_OBJECT
public:
    /** Adds itself to the view and its part to the status bar of the window (statusPart()), and joins the list of the host. */
    explicit BedLine(const ModeHost &host);
    ~BedLine() override;

    QWidget *statusPart() const override { return m_part; }
    QList<SearchEntry> searchEntries() const override;
    bool useEntry(const QString &id) override;
    void projectStarted() override;
    void draw(render::View &view, const ViewColours &colours) override;

    /** Opens the printer picker; the check follows what is chosen there. */
    void choosePrinter();
    /** What the line says now. */
    QString text() const;
    /** The bodies that do not fit, by ID, as they are outlined. */
    const QStringList &unfit() const { return m_unfit; }

signals:
    /** Orient was clicked for the first body that does not fit. */
    void orientWanted(const QString &body);

private:
    void check();
    void showPart();

    Project &m_project;
    const Settings &m_settings;
    Selection &m_selection;
    ToolRegister &m_tools;
    Viewport &m_viewport;
    WorkspaceSwitch &m_workspaces;
    QPointer<QWidget> m_part; ///< Belongs to the status bar once the window has put it there.
    QLabel *m_sign;
    ClickLabel *m_line;
    QPushButton *m_split, *m_orient;
    QStringList m_unfit;
    QTimer m_later{this}; ///< Asks the core once for a row of changes.
};
