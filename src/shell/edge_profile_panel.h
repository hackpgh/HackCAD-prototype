/**
 * @file
 * The fields of the Edge profile tool in the properties panel (SCR-MODEL-12).
 */
#pragma once

#include "edges_panel.h"
#include "project.h"
#include "tool_panel.h"

#include <QJsonObject>
#include <QLatin1StringView>
#include <QList>
#include <QString>
#include <QWidget>

#include <cstdint>
#include <utility>

class QAbstractButton;
class QButtonGroup;
class QComboBox;
class QFormLayout;
class QLabel;
class QPushButton;
class ValueField;

/**
 * The panel of SCR-MODEL-12: the sketch of the profile (E1), the edges it runs round with a cross that takes them away (E2), Cut, Join
 * or New body, Cut at first (E3), the fit, None at first (E4), Upside down and Other side, which turn the profile over (E5), and the
 * inset, 0 at first, which takes =name (E6). Then a red line for what keeps the step from being added, an amber one for what is worth a
 * look, and OK and Cancel. It changes nothing in the project; whoever has it sends add_edge_profile with arguments().
 */
class EdgeProfilePanel : public ToolPanel {
    Q_OBJECT
public:
    EdgeProfilePanel(Project &project, QWidget *parent);

    /** Starts again with what a new step has: no sketch, no edge, Cut, no fit, not turned, no inset. */
    void reset();
    /** The sketches that can be the profile, as ID and name, in their order; the one chosen stays while it is one of them. */
    void setSketches(const QList<std::pair<QString, QString>> &sketches);
    /** Shows the settings of a step that is opened again (R-HIST-013), with the formula of its inset. */
    void load(const Project &project, const QJsonObject &settings, const QJsonObject &formulas);

    /** The ID of the sketch of the profile; empty while none is chosen. */
    QString sketch() const;
    /** Chooses the sketch with this ID; none when there is no such sketch in the list. */
    void setSketch(const QString &sketch);
    /** The edges it runs round (E2). */
    const QList<PickedEdge> &edges() const { return m_edges; }
    /** Adds the edges that are not picked yet. */
    void addEdges(const QList<PickedEdge> &edges);
    /** Takes these edges away where they are picked. */
    void removeEdges(const QList<PickedEdge> &edges);
    /** Whether the edge with this number in the shown body is picked. */
    bool hasEdge(std::uint32_t number) const;
    /** Takes all edges away. */
    void clearEdges();
    /** "cut", "join" or "new_body" (E3). */
    QString operation() const;
    void setOperation(const QString &operation);
    /** "none" or the name of a fit (E4). */
    QString fit() const;
    void setFit(const QString &fit);
    bool isUpsideDown() const;
    bool isOtherSide() const;

    /** Puts what was typed in the inset to use; false, with the focus on it, when it has no value. */
    bool read();
    /** The arguments of add_edge_profile without the part. */
    QJsonObject arguments() const;
    /** Shows why the step cannot be added; an empty text takes it away. */
    void refuse(const QString &reason);
    QString problem() const;
    /** Shows in amber what is worth a look though the step can be added; empty takes it away. */
    void warn(const QString &words);
    QString warning() const;
    /** Turns OK on or off: off while the ghost is red. */
    void setAcceptable(bool acceptable);
    bool isAcceptable() const;
    /** Puts the focus on the sketch while there is none, or on the inset. */
    void enter();
    /** Gives the rows their names of SCR-MODEL-12 while the tool is on, and takes them away when it ends. */
    void nameParts(bool named);

    QComboBox &profileBox() const { return *m_profile; }
    QComboBox &fitBox() const { return *m_fit; }
    /** The button of "cut", "join" or "new_body". */
    QAbstractButton &operationButton(const QString &operation) const;
    QPushButton &upsideDownButton() const { return *m_upsideDown; }
    QPushButton &otherSideButton() const { return *m_otherSide; }
    ValueField &insetField() const { return *m_inset; }
    /** "3 edges", or what to do while there is none. */
    QString edgeText() const;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void showEdges();
    void changed();

    bool m_filling = false;
    QList<PickedEdge> m_edges;
    QComboBox *m_profile, *m_fit;
    QButtonGroup *m_operation;
    QPushButton *m_upsideDown, *m_otherSide;
    ValueField *m_inset;
    QLabel *m_edgeCount, *m_problem, *m_warning;
    QFormLayout *m_form = nullptr;
    QPushButton *m_ok = nullptr;
    QList<std::pair<QWidget *, QLatin1StringView>> m_parts;
};
