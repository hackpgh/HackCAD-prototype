/**
 * @file
 * The Split view, SCR-MODEL-03 and R-HIST-012: the part after one step on the left, the part in the 3D view on the right.
 */
#pragma once

#include "selection.h"
#include "view_layer.h"

#include <QObject>
#include <QPointer>
#include <QString>

class Project;
class QBoxLayout;
class QLabel;
class QToolButton;
class QWidget;
class StepPictures;
class Timeline;
class Viewport;
struct ModeHost;

/**
 * Puts a second view beside the 3D view while it is open, which shows the shapes that StepPictures read for one step, with what the
 * step changed in orange (R-HIST-012 C4). Nothing in it can be edited: a click on a face opens the step that made it (C8), a click on
 * another step of the timeline shows that step instead of rolling the history back (C7). The two cameras move together until
 * "Cameras linked" is clicked (C5). It changes neither the document nor the rollback bar (C2).
 */
class SplitView : public QObject {
    Q_OBJECT
public:
    /** A split of the 3D view of the host, which shows these pictures' shapes; both must live longer. */
    SplitView(const ModeHost &host, StepPictures &pictures, QObject *parent = nullptr);
    ~SplitView() override;

    /** Opens it, or shows another step in it. */
    void open(const QString &step);
    /** Goes back to the single view. */
    void close();
    bool isOpen() const { return !m_step.isEmpty(); }
    /** The step on the left; empty while it is closed. */
    const QString &step() const { return m_step; }
    /** Whether the two cameras move together. */
    bool isLinked() const { return m_linked; }
    void setLinked(bool linked);
    /** The left view; null before the first opening. */
    Viewport *left() const;
    /** The row of labels and buttons over the two views; null before the first opening. */
    QWidget *header() const;

signals:
    /** It was opened or closed. */
    void openChanged();

private:
    /** Draws the change of the step in orange, and takes every click: the left side cannot be edited. */
    class Changes : public ViewLayer {
    public:
        explicit Changes(SplitView &split) : m_split(split) {}
        void draw(render::View &view, const ViewColours &colours) override;
        bool click(const QPointF &at) override;

    private:
        SplitView &m_split;
    };

    void build();
    void showStep();
    void showLabels();
    void follow(Viewport &from, Viewport &to);
    QString shownStep() const;

    Project &m_project;
    StepPictures &m_pictures;
    Viewport &m_main;
    Timeline &m_timeline;
    QBoxLayout &m_middle;
    Selection m_ownSelection; ///< Of the left view, which selects nothing.
    Changes m_changes{*this};
    QPointer<Viewport> m_left;
    QPointer<QWidget> m_header;
    QBoxLayout *m_row = nullptr; ///< The two views side by side, while open.
    QLabel *m_leftLabel = nullptr, *m_rightLabel = nullptr, *m_notBuilt = nullptr;
    QToolButton *m_link = nullptr, *m_close = nullptr;
    QString m_step;
    QString m_mainName; ///< The spoken name of the 3D view while it is alone.
    bool m_linked = true, m_following = false;
};
