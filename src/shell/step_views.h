/**
 * @file
 * The pictures of the steps, their hover preview and the Split view, as a mode of the workspace (R-HIST-011, R-HIST-012).
 */
#pragma once

#include "final_result.h"
#include "split_view.h"
#include "step_framing.h"
#include "step_pictures.h"
#include "workspace_mode.h"

#include <QObject>
#include <QPointer>
#include <QString>
#include <QTimer>

class FloatingCard;
class QAction;
class QLabel;
class QToolButton;
class StatusBlock;

/**
 * Gives the timeline its pictures while the setting says so (R-HIST-011 C8), shows the enlarged picture of a step that is hovered for
 * half a second in the lower right corner of the 3D view (R-HIST-012 C1, SCR-MODEL-02 E6), and opens and closes the Split view with
 * V (C3). Esc closes the Split view too (SCR-MODEL-03 I5).
 */
class StepViews : public QObject, public WorkspaceMode {
    Q_OBJECT
public:
    /** How long a step is hovered before its preview shows, in milliseconds (C1). */
    static constexpr int WAIT = 500;
    /** The size of the preview's picture, in units of the desktop: one and a half times that of the timeline. */
    static constexpr int WIDTH = 240, HEIGHT = 165;

    /** Listens to the host and joins its list. */
    explicit StepViews(const ModeHost &host);
    ~StepViews() override;

    StepPictures &pictures() { return m_pictures; }
    SplitView &split() { return m_split; }
    /** What brings a chosen step into view (R-VIEW-017). */
    StepFraming &framing() { return m_framing; }
    /** The finished part while a sketch is open (R-HIST-016). */
    FinalResult &result() { return m_result; }
    /** The hover preview; null before it is first shown. */
    QWidget *preview() const;
    /** The step whose preview shows; empty when none does. */
    const QString &previewed() const { return m_previewed; }
    /** Opens the Split view for the hovered step, else the chosen one, or closes it (I6). */
    void toggleSplit();

    bool wantsEscape() const override { return m_split.isOpen(); }
    void escape() override { m_split.close(); }
    QList<ModeMenuItem> menuItems() const override;
    void workspaceLeft() override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void followSetting();
    void hovered(const QString &step);
    void showPreview();
    void hidePreview();
    void buildPreview();
    void placePreview();

    Settings &m_settings;
    Timeline &m_timeline;
    Viewport &m_viewport;
    StepPictures m_pictures;
    SplitView m_split;
    StepFraming m_framing;
    FinalResult m_result; ///< After the pictures, which it uses.
    QAction *m_splitAction;
    QPointer<const StatusBlock> m_block; ///< Which the preview stands over.
    QPointer<FloatingCard> m_card;
    QLabel *m_picture = nullptr, *m_place = nullptr, *m_value = nullptr;
    QToolButton *m_splitButton = nullptr;
    QTimer m_wait, m_leave;
    QString m_waiting, m_previewed;
    bool m_onCard = false;
};
