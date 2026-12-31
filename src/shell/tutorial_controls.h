/**
 * @file
 * The controls that the tutorials point at: the names in data/tutorials, and where each one is in the window now.
 */
#pragma once

#include "workspace_mode.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonObject>
#include <QPointer>
#include <QRectF>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <functional>
#include <map>
#include <optional>

class QAction;
class SketchMode;

/** What a tutorial points at: a widget, a part of one such as a tab, or a point in the 3D view. */
struct TutorialPlace {
    QPointer<QWidget> widget; ///< Null for nothing.
    QRectF area;              ///< In the widget; around the point when it is one.
    bool isPoint = false;

    explicit operator bool() const { return widget; }
    bool operator==(const TutorialPlace &) const = default;
};

/** What a member does next, as the panel says it. */
struct TutorialAction {
    QString text;
    TutorialPlace place;
    QJsonObject data; ///< The action of the step, as the view `tutorial` gives it; empty for a way back to the step.
};

/**
 * Finds the controls of a tutorial by the names that the core allows (`tutorial_controls()`), and says which of the actions of a step
 * comes next, from what is open in the window: nothing is remembered, so any way to a place in a step will do.
 */
class TutorialControls {
    Q_DECLARE_TR_FUNCTIONS(TutorialControls)
public:
    /** The controls of the window of this host. `exports` is the button Export of the tutorial's own panel. */
    TutorialControls(const ModeHost &host, QWidget &exports);

    /** All names, sorted. */
    QStringList names() const;
    /** What to do next in a step with these actions, or how to come back to it. */
    TutorialAction next(const QJsonArray &actions) const;
    /** Where the control of an action is; nothing while it cannot be used. */
    TutorialPlace place(const QJsonObject &action) const;
    /** Goes to the Model workspace when the step begins there. */
    void reveal(const QJsonArray &actions) const;
    /** Selects nothing when what is selected keeps the tool that a new step begins with out of the toolbar. */
    void freeHands(const QJsonArray &actions) const;
    /** Ends the tool and the sketch that are open, before a step is done for the member. */
    void endTools() const;
    /** Where a point of the data is in the view, in its units: three numbers are shares of the model's box, two are of the sketch. */
    std::optional<QPointF> pointOf(const QJsonArray &point) const;

private:
    struct Control {
        std::function<TutorialPlace()> find;
        /** Whether what an action asks of it has happened, while the tool that it belongs to goes on; a press is always answered. */
        std::function<bool(const QJsonObject &action)> isAnswered;
    };

    SketchMode &sketch() const;
    TutorialPlace placeOf(QWidget *widget) const;
    TutorialPlace named(const QString &name) const;
    TutorialPlace tool(QAction *action) const;
    TutorialPlace tab(int workspace) const;
    TutorialPlace inView(const QJsonObject &action) const;
    /** Whether the point to click is on a side of the model that the camera does not see. */
    bool isTurnedAway(const QJsonObject &action) const;
    /** The action with its place, or first how to turn the view when the place is on the far side. */
    TutorialAction asked(const QJsonObject &action) const;
    bool isActive(const QString &tool) const;
    bool isThere(const QJsonObject &action) const;
    bool isAnswered(const QJsonObject &action) const;
    bool hasFace() const;
    bool hasPicks(const QString &tool, qsizetype count) const;
    /** Whether the toolbar is without the tool of the action because of what is selected. */
    bool isToolAway(const QJsonObject &action) const;
    TutorialAction wayBack(const QJsonObject &first) const;

    ModeHost m_host;
    std::map<QString, Control> m_controls;
};
