/**
 * @file
 * The Drawing workspace as a mode of the window (SCR-DRAW-01).
 */
#pragma once

#include "drawing_page.h"
#include "workspace_mode.h"

#include <QObject>
#include <QJsonValue>
#include <QPointer>
#include <QStringList>

class Project;
class QCheckBox;
class QComboBox;
class QLabel;
class Selection;
class WorkspaceSwitch;

/**
 * While Drawing is shown, its page lies over the 3D view (DrawingPage) and the properties show the view that is chosen on the
 * sheet (E7). Its tools (E4) are not built: the toolbar says so, as in other workspaces without tools. New sheet opens DLG-DRAW-01 with the parts selected in Model chosen already.
 */
class DrawingMode : public QObject, public WorkspaceMode {
    Q_OBJECT
public:
    /** Builds the page and the properties, and joins the list of the host. */
    explicit DrawingMode(const ModeHost &host);

    std::optional<QString> hint() const override;
    std::optional<QString> name() const override;
    std::optional<QString> properties() const override;
    bool isOpen() const override;
    QWidget *overView() const override;
    void projectStarted() override;

    /** The page, which the view deletes. */
    DrawingPage *page() const { return m_page; }
    /** Opens New sheet over the window; the sheet it adds is opened. */
    void newSheet();

private:
    QWidget *makeProperties();
    void showProperties();
    void setView(const QString &setting, const QJsonValue &value);
    QStringList chosenParts() const;

    Project &m_project;
    Selection &m_selection;
    WorkspaceSwitch &m_workspaces;
    QPointer<DrawingPage> m_page; ///< The view deletes it.
    QWidget *m_properties = nullptr;
    QComboBox *m_scale = nullptr;
    QCheckBox *m_hidden = nullptr, *m_smooth = nullptr, *m_refs = nullptr;
};
