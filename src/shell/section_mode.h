/**
 * @file
 * The section view (SCR-SHELL-07, R-VIEW-006): a plane that hides one side of the model in the 3D view, with cut faces where it goes through.
 */
#pragma once

#include "extrude_arrow.h"
#include "section_panel.h"
#include "vec.h"
#include "view_layer.h"
#include "view_pill.h"
#include "workspace_mode.h"

#include <QList>
#include <QObject>
#include <QPointF>
#include <QPointer>
#include <QString>

#include <memory>
#include <optional>

class QAction;
class Viewport;

namespace render {
class Body;
}

/**
 * A way of looking and no feature: nothing of the project changes (R-VIEW-006 C5). While the panel is open the plane and its arrow show in the
 * view; "Done", or starting a tool, closes the panel and leaves the slice, and the chip "Section on" says so (C7). It works while a
 * sketch is open too.
 */
class SectionMode : public QObject, public WorkspaceMode, public ViewLayer {
    Q_OBJECT
public:
    /** Joins the list of the host; it has to come before the open sketch, as its Esc wins over that one's. */
    explicit SectionMode(const ModeHost &host);
    ~SectionMode() override;

    /** Whether a slice is on, with the panel or without it. */
    bool isOn() const { return m_plane.has_value(); }
    /** Whether the panel is open. */
    bool isPanelOpen() const { return m_isPanelOpen; }
    /** SCR-SHELL-07.E6, hidden while the panel is open or no slice is on. */
    ViewPill &chip() const { return *m_chip; }
    /** Opens the panel: on the slice there is, or with a new one through the middle of the model. */
    void open();

    std::optional<QString> hint() const override;
    bool hintIsNeeded() const override { return m_isPanelOpen; }
    std::optional<QString> name() const override;
    std::optional<QString> properties() const override;
    bool wantsEscape() const override { return m_isPanelOpen; }
    void escape() override { closeSection(); }
    QList<SearchEntry> searchEntries() const override;
    bool useEntry(const QString &id) override;
    QList<ModeMenuItem> menuItems() const override { return {{QStringLiteral("viewMenu"), m_action}}; }
    void projectStarted() override { closeSection(); }
    void workspaceLeft() override { closePanel(); }

    void draw(render::View &view, const ViewColours &colours) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool move(const QMouseEvent &event) override;
    bool release(const QMouseEvent &event) override;
    bool key(QKeyEvent &event) override;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    /** Where the plane is. */
    struct Plane {
        SectionPanel::Plane kind;
        render::Vec3 start; ///< A point of it at offset 0.
        render::Vec3 into;  ///< The way a positive offset goes, of length 1: away from the eye, or into the body of a picked face.
        double offset = 0;
        bool isFlipped = false; ///< Shows what lies before the plane instead of what lies behind it.
    };

    void choosePlane(SectionPanel::Plane kind);
    void standThroughMiddle(SectionPanel::Plane kind);
    void pickFace(const QPointF &at);
    void moveTo(double offset);
    void flip();
    void show();
    void closePanel();
    void closeSection();
    void placeChip();
    void frame();
    bool canStart() const;

    ModeHost m_host;
    Viewport &m_viewport;
    SectionPanel *m_panel; ///< In the properties, which own it.
    QAction *m_action;
    QPointer<ViewPill> m_chip;
    std::optional<Plane> m_plane;
    bool m_isPanelOpen = false;
    bool m_opened = false;    ///< Whether the properties came over the view for it, in a narrow window.
    bool m_waits = false;     ///< For a click on a face (E1).
    bool m_isCurved = false;  ///< The face that was clicked last is not flat (S3).
    std::optional<QPointF> m_pressed;
    std::optional<double> m_held; ///< Where the arrow is held during a drag, from the plane along it.
    ExtrudeArrow m_arrow;
    std::shared_ptr<const render::Body> m_fill, m_edge; ///< The rectangle that stands for the plane (E2), where it is now.
};
