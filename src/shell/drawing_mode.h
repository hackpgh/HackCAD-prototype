/**
 * @file
 * The Drawing workspace as a mode of the window (SCR-DRAW-01).
 */
#pragma once

#include "dimension_tool.h"
#include "drawing_bar.h"
#include "drawing_page.h"
#include "face_tool.h"
#include "hole_tool.h"
#include "section_tool.h"
#include "sheet_import.h"
#include "file_saving.h"
#include "turning_template_dialog.h"
#include "workspace_mode.h"

#include <QJsonValue>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QStringList>

#include <utility>

class Project;
class QCheckBox;
class SheetTolerance;
class SymbolProperties;
class QComboBox;
class QLabel;
class Selection;
class WorkspaceSwitch;

/**
 * While Drawing is shown, its page lies over the 3D view (DrawingPage) and the properties show the view or the dimension that is
 * chosen on the sheet (E7). Its bar has the tools that are built (E4): Section and Detail (SectionTool), Dimension (DimensionTool),
 * Import model dims (SheetImport), Hole table (HoleTool), Finish symbol and Tolerance (FaceTool, with its panel in SymbolProperties).
 * A dimension whose edge is gone asks for another edge in the hint bar (S3), and a sheet that does not show how deep a pocket is
 * offers a section there (E5). New sheet opens DLG-DRAW-01 with the parts selected in
 * Model chosen already. Turning template opens DLG-WOOD-02 for the turned part that is selected, or for the only one.
 */
class DrawingMode : public QObject, public WorkspaceMode {
    Q_OBJECT
public:
    /** Builds the page and the properties, and joins the list of the host. */
    explicit DrawingMode(const ModeHost &host);

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override;
    QStringList choices() const override;
    void choose(int choice) override;
    std::optional<QString> name() const override;
    std::optional<QString> properties() const override;
    bool isOpen() const override;
    QWidget *overView() const override;
    QWidget *bar() const override;
    bool wantsEscape() const override;
    void escape() override;
    QList<SearchEntry> searchEntries() const override;
    bool useEntry(const QString &entry) override;
    void projectStarted() override;
    void workspaceLeft() override;

    /** The page, which the view deletes. */
    DrawingPage *page() const { return m_page; }
    /** The tool Dimension of the page. */
    DimensionTool *dimensionTool() const { return m_tool; }
    /** The tools Section and Detail of the page. */
    SectionTool *sectionTool() const { return m_sections; }
    /** The tool Hole table of the page. */
    HoleTool *holeTool() const { return m_holes; }
    /** The tools Finish symbol and Tolerance of the page. */
    FaceTool *faceTool() const { return m_faces; }
    /** The finish and the panel Tolerance in the properties. */
    SymbolProperties *symbolProperties() const { return m_symbols; }
    /** The import of the page. */
    SheetImport *sheetImport() const { return m_import; }
    /** Opens New sheet over the window; the sheet it adds is opened. */
    void newSheet();
    /** Opens the full-size template of a turned part, or says which part to select. */
    void openTemplate();
    /** Opens Plan set over the window (DLG-WOOD-03). @param sheet is ticked, also when the project has it left out */
    void openPlans(const QString &sheet = {});
    /** For tests: asks where to save the plans. */
    void setPlansFile(FileSaving::AskFile askFile) { m_askPlansFile = std::move(askFile); }
    /** For tests: what the template dialog has others do. */
    void setTemplateWork(TurningTemplateDialog::Work work) { m_templateWork = std::move(work); }
    /** Goes to a sheet and chooses a dimension or a geometric tolerance on it, as soon as the sheet is read. */
    void showDimension(const QString &sheet, const QString &dimension);

private:
    QWidget *makeProperties();
    void showProperties();
    void showTools();
    bool hasPlans() const;
    void useTool(DrawingBar::Tool tool);
    DrawingBar::Tool toolOn() const;
    bool toolIsOn() const;
    void stopTools();
    bool isAsking() const;
    QJsonObject depthToShow() const;
    void remove(const QString &dimension, const QString &view, const QString &table);
    void removeSymbol(const QJsonObject &symbol);
    void chooseForTable(int choice);
    void chooseForSymbol(int choice);
    void openSource(const QString &dimension);
    void setView(const QString &setting, const QJsonValue &value);
    QStringList chosenParts() const;

    ModeHost m_host;
    Project &m_project;
    Selection &m_selection;
    WorkspaceSwitch &m_workspaces;
    QPointer<DrawingPage> m_page; ///< The view deletes it.
    QPointer<DimensionTool> m_tool;  ///< The page's.
    QPointer<SectionTool> m_sections; ///< The page's.
    QPointer<HoleTool> m_holes;      ///< The page's.
    QPointer<FaceTool> m_faces;      ///< The page's.
    QPointer<SheetImport> m_import;  ///< The page's.
    TurningTemplateDialog::Work m_templateWork = TurningTemplateDialog::systemWork();
    FileSaving::AskFile m_askPlansFile = &FileSaving::askSystem;
    DrawingBar *m_bar = nullptr;
    QString m_problem; ///< Why the project refused what was last done on the sheet; until something else is chosen.
    QWidget *m_properties = nullptr;
    QComboBox *m_scale = nullptr;
    SheetTolerance *m_tolerance = nullptr; ///< In the properties, which own it.
    SymbolProperties *m_symbols = nullptr; ///< In the properties, which own it.
    QCheckBox *m_hidden = nullptr, *m_smooth = nullptr, *m_refs = nullptr;
};
