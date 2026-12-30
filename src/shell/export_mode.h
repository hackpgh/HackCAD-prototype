/**
 * @file
 * Export in the window: its place in the menu and the search, and the open edges that it shows (R-XCH-002 C5, R-XCH-003).
 */
#pragma once

#include "cutting_dialog.h"
#include "export_dialog.h"
#include "pdf_dialog.h"
#include "view_layer.h"
#include "workspace_mode.h"

#include "renderer.h"

#include <QList>
#include <QObject>
#include <QSize>
#include <QString>

#include <functional>
#include <memory>
#include <optional>
#include <utility>

class QAction;
class WorkspaceSwitch;

/**
 * "Export…" in the File menu, Ctrl+E (Cmd+E), and "Export" in the search open DLG-EXPORT-01 for the bodies that are selected, or for
 * every body in the view when none is; a reference and what is bought only when it alone is selected (R-FAB-002 C1). In Drawing the menu and the key open DLG-EXPORT-03, for a PDF of the sheets, as "Export PDF" in
 * the search and PDF in DLG-EXPORT-01 do from everywhere.
 *
 * "Show me" for a body that is not closed leaves its open edges in the view: red and thick over everything, with a warning triangle, and
 * the view moves to them. They go with Esc, and when the bodies change.
 *
 * DXF and SVG in the dialog, for a face or one sketch that is selected, and "Export for cutting…" in the menu of a face or of a sketch
 * in the model tree open DLG-EXPORT-02 (I1).
 */
class ExportMode : public QObject, public ViewLayer, public WorkspaceMode {
    Q_OBJECT
public:
    /** Adds itself to the view, and joins the list of the host. */
    explicit ExportMode(const ModeHost &host);

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override { return isShown(); }
    bool wantsEscape() const override { return isShown(); }
    void escape() override { hideOpenEdges(); }
    QList<SearchEntry> searchEntries() const override;
    bool useEntry(const QString &id) override;
    QList<ModeMenuItem> menuItems() const override;
    void projectStarted() override { hideOpenEdges(); }
    void draw(render::View &view, const ViewColours &colours) override;

    /** What the dialog has others do, from now on; for tests. */
    void setWork(ExportDialog::Work work) { m_work = std::move(work); }
    /** What the cutting dialog has others do, from now on; for tests. */
    void setCuttingWork(CuttingDialog::Work work) { m_cuttingWork = std::move(work); }
    /** What the PDF dialog has others do, from now on; for tests. */
    void setPdfWork(PdfDialog::Work work) { m_pdfWork = std::move(work); }
    /**
     * Opens the dialog, and does what the member asked for there.
     * @param format chosen at first, such as `3mf` from the Print tab; empty for that of the last export
     * @param bodies those to export, such as the printed ones; empty for the selected or the visible ones
     */
    void open(const QString &format = {}, const QStringList &bodies = {});
    /** Opens DLG-EXPORT-02 for `{"sketch":id}` or `{"body":id,"face":n}`; `format` is `dxf` or `svg` when one was chosen already. */
    void openCutting(const QByteArray &request, const QString &format = {});
    /** Opens DLG-EXPORT-03, and what the member asked for there: a new sheet, or a dimension that needs a look. */
    void openPdf();
    /** Opens DLG-PARAM-04, which writes a file per variant of the table (R-PRM-016). */
    void openBatch();
    /** Opens the export into a folder for each process (R-FAB-003). */
    void openByProcess();
    /** Shows where a body is open, and moves the view there. */
    void showOpenEdges(const ExportBody &body);

private:
    void hideOpenEdges();
    void split(const QString &body);

    Project &m_project;
    Settings &m_settings;
    Selection &m_selection;
    ToolRegister &m_tools;
    Viewport &m_viewport;
    WorkspaceModes &m_modes;
    WorkspaceSwitch &m_workspaces;
    std::function<void()> m_showModel;
    ExportDialog::Work m_work = ExportDialog::systemWork();
    CuttingDialog::Work m_cuttingWork = CuttingDialog::systemWork();
    PdfDialog::Work m_pdfWork = PdfDialog::systemWork();
    QAction *m_action, *m_batch, *m_byProcess;
    QString m_name; ///< Of the body whose open edges are shown.
    std::shared_ptr<const render::Body> m_edges;
    render::Vec3 m_middle; ///< Of the open edges.
    std::shared_ptr<const render::Image> m_sign;
    double m_signScale = 0;
};
