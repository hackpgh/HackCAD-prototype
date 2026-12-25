/**
 * @file
 * The Drawing workspace as a mode of the window (SCR-DRAW-01).
 */
#pragma once

#include "dimension_tool.h"
#include "drawing_page.h"
#include "sheet_import.h"
#include "workspace_mode.h"

#include <QJsonValue>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QStringList>

class DrawingBar;
class Project;
class QCheckBox;
class QComboBox;
class QLabel;
class Selection;
class WorkspaceSwitch;

/**
 * While Drawing is shown, its page lies over the 3D view (DrawingPage) and the properties show the view or the dimension that is
 * chosen on the sheet (E7). Its bar has the tools that are built (E4): Dimension (DimensionTool) and Import model dims (SheetImport).
 * A dimension whose edge is gone asks for another edge in the hint bar (S3). New sheet opens DLG-DRAW-01 with the parts selected in
 * Model chosen already.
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
    /** The import of the page. */
    SheetImport *sheetImport() const { return m_import; }
    /** Opens New sheet over the window; the sheet it adds is opened. */
    void newSheet();

private:
    QWidget *makeProperties();
    void showProperties();
    void showTools();
    void useDimension();
    void remove(const QString &dimension, const QString &view);
    void openSource(const QString &dimension);
    void setView(const QString &setting, const QJsonValue &value);
    QStringList chosenParts() const;

    ModeHost m_host;
    Project &m_project;
    Selection &m_selection;
    WorkspaceSwitch &m_workspaces;
    QPointer<DrawingPage> m_page; ///< The view deletes it.
    QPointer<DimensionTool> m_tool;  ///< The page's.
    QPointer<SheetImport> m_import;  ///< The page's.
    DrawingBar *m_bar = nullptr;
    QString m_problem; ///< Why the project refused what was last done on the sheet; until something else is chosen.
    QWidget *m_properties = nullptr;
    QComboBox *m_scale = nullptr;
    QCheckBox *m_hidden = nullptr, *m_smooth = nullptr, *m_refs = nullptr;
};
