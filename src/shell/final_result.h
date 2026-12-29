/**
 * @file
 * The finished part while a sketch is open (R-HIST-016, SCR-MODEL-04 E3, E6, S5).
 */
#pragma once

#include "ghosts.h"
#include "scene.h"
#include "view_layer.h"

#include <QObject>
#include <QString>

#include <memory>

class QAbstractButton;
class QWidget;
class SketchMode;
class StepEdit;
class StepPictures;
class Viewport;
struct ModeHost;

/**
 * While a sketch that later steps are built on is open, the view shows the finished part (C1) and the banner has the switch "Result" and
 * "At this step", SCR-MODEL-04.E3; "At this step" shows the part as it was just before the first of those steps, from the pictures of
 * the history, and leaves the rollback where it is (C2). Result is chosen at each opening.
 *
 * Over the part it draws dashed the edges of the part as it was when the sketch was opened that are no longer there, E6 (C5), until the
 * sketch is finished; At this step hides them (S5). A later step that fails leaves the last good solid in the view, which the core keeps
 * (C6).
 */
class FinalResult : public QObject, public ViewLayer {
    Q_OBJECT
public:
    /** Works in the view of the host with the pictures of its timeline, which must live longer; puts its switch into the banner. */
    FinalResult(const ModeHost &host, StepPictures &pictures, QObject *parent = nullptr);
    ~FinalResult() override;

    /** Whether the finished part shows, not the part at the step of the sketch. */
    bool showsResult() const { return m_showsResult; }
    /** The old edges that are drawn dashed; empty when none are. */
    const render::Lines &outline() const { return m_outline; }

    void draw(render::View &view, const ViewColours &colours) override;

private:
    void sketchChanged();
    void choose(bool result);
    void showStep();
    void compare();

    Viewport &m_viewport;
    StepPictures &m_pictures;
    SketchMode &m_sketch;
    StepEdit &m_edit;
    QWidget *m_switch;
    QAbstractButton *m_result, *m_atStep;
    QString m_open;          ///< The sketch that is open; empty when none is.
    bool m_showsResult = true;
    bool m_stands = false;   ///< The view shows the part at the step in place of the finished one.
    render::Scene m_before;  ///< The bodies when the sketch was opened.
    render::Lines m_outline; ///< Their edges that are gone.
    std::shared_ptr<const render::Body> m_dashes;
};
