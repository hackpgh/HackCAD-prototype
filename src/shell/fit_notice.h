/**
 * @file
 * What a joint that was just made or changed left open (SCR-WOOD-03 S3, I5): told in the properties and outlined in the view.
 */
#pragma once

#include "fit_places.h"
#include "view_layer.h"
#include "workspace_mode.h"

#include <QList>
#include <QObject>
#include <QPointer>

class FitTest;
class QLabel;
class QVBoxLayout;
class QWidget;

/**
 * When a change brings gaps or overlaps that were not there before, the largest of them stands under the properties with "Fix fit" and
 * "Show", and all new ones are outlined, without asking for it. It goes when they are repaired, or when somebody closes it or opens
 * the tool Test fit, which shows them all. What was there when a project was opened is not told: nobody just did it.
 */
class FitNotice : public QObject, public ViewLayer {
    Q_OBJECT
public:
    FitNotice(const ModeHost &host, FitTest &test);
    ~FitNotice() override;

    /** The new places, the largest first; empty when nothing is told. */
    const QList<FitPlace> &places() const { return m_marks.places(); }
    /** What stands in the properties; hidden while nothing is told. */
    QWidget *told() const { return m_box; }

    void draw(render::View &view, const ViewColours &colours) override;

signals:
    /** Somebody wants to see this place, in the tool. */
    void showWanted(const FitPlace &place);

private:
    void look();
    void show(const QList<FitPlace> &places);
    void turn();
    bool isFree() const;

    ModeHost m_host;
    FitTest &m_test;
    QPointer<QWidget> m_box; ///< The layout of the properties owns it.
    QVBoxLayout *m_card;
    QLabel *m_more, *m_problem;
    QList<FitPlace> m_known; ///< What the last test found.
    bool m_isOpened = true;  ///< The next answer is the first one of this project.
    FitMarks m_marks;
};
