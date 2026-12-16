/**
 * @file
 * The panel with the parameters as a mode of the workspace.
 */
#pragma once

#include "workspace_mode.h"

#include <QObject>
#include <QPointer>

class ParametersPanel;

/** Builds the panel Parameters over the 3D view, with its tool, which keeps it open for as long as it is on (SCR-PARAM-01). */
class ParametersMode : public QObject, public WorkspaceMode {
    Q_OBJECT
public:
    /** Builds the panel and joins the list of the host. */
    explicit ParametersMode(const ModeHost &host);

    /** The panel is over the view while it is shown, and F6 goes into it instead of the view. */
    QWidget *overView() const override;

private:
    void showPlace(const ModeHost &host, const QString &id, const QString &field);

    QPointer<ParametersPanel> m_panel; ///< The view deletes it.
};
