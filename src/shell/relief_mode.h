/**
 * @file
 * The tool Relief: a greyscale picture, or the surface of a model, as a carved body (DLG-CAM-05, R-CAM-031, R-CAM-032).
 */
#pragma once

#include "model_operation_mode.h"
#include "relief_panel.h"

#include <QJsonObject>
#include <QPointF>
#include <QString>

#include <functional>
#include <optional>

class QTimer;

/**
 * Without a face the relief lies at the origin; a click puts it on a face, also on a round one. A picture that is dropped on the view
 * while the tool is on is read. The body is a feature as any other: trimmed, joined and printed, but not milled yet.
 */
class ReliefMode : public ModelOperationMode {
    Q_OBJECT
public:
    /** Joins the list of the host, and makes the tool "carved_relief" work. */
    explicit ReliefMode(const ModeHost &host);
    ~ReliefMode() override;

    ReliefPanel &panel() const { return *m_panel; }
    /** The face it goes on, as the core names it; empty at the origin. */
    const QJsonObject &face() const { return m_face; }
    /** The ghost of the step. */
    const PreviewGhost &shownGhost() const { return ghost(); }
    /** Says how the place for a depth picture is asked for; for tests. */
    void setAskFile(std::function<QString(QWidget &, const QString &)> ask) { m_askFile = std::move(ask); }

    MODEL_OPERATION_PUBLIC_OVERRIDES
    bool hintFades() const override;

private:
    std::optional<bool> hasOwnPick(const QString &what) const override;
    MODEL_OPERATION_STEP_OVERRIDES
    bool load(const QJsonObject &step) override;
    void readBodies();
    void pickFace(const render::Item &face, const render::Vec3 &at);
    void leaveFace();
    void allow();
    void savePicture();

    ReliefPanel *m_panel;
    Settings &m_settings;
    std::function<QString(QWidget &, const QString &)> m_askFile;
    QTimer *m_soon; ///< Until the ghost is asked for: a slider sends many values.
    QJsonObject m_face;
    std::optional<render::Item> m_shown; ///< The face in the view; none for a step that is opened again.
    std::optional<render::Vec3> m_at;    ///< On a round face: the place that was clicked.
};
