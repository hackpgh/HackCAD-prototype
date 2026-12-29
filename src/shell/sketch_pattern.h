/**
 * @file
 * The sketch pattern in the view: the tool Sketch pattern, the count beside every pattern, and what a right-click on a copy offers.
 */
#pragma once

#include "sketch_canvas.h"
#include "sketch_picks.h"
#include "sketch_tool.h"

#include <QJsonObject>
#include <QPointF>
#include <QString>
#include <QStringList>

#include <optional>

class Project;
class QMenu;

/**
 * Repeats shapes of the open sketch, R-SKT-014 C2 to C8. The tool takes the shapes that are selected, or those that are clicked until
 * Enter, and makes a pattern of three in a row at once; its numbers are then in the panel (SketchPatternPanel). For the panel it also
 * picks the line that gives a direction and the point that a circular pattern goes around. In the view it writes "× 5" beside each
 * pattern, and the menu of a copy has Break link.
 */
class SketchPattern : public SketchToolObject {
    Q_OBJECT
public:
    /** The tool of the bar, and the picks for the panel, which have no button. */
    static constexpr QLatin1StringView TOOL{"pattern"}, FIRST_LINE{"pattern_line"}, SECOND_LINE{"pattern_line2"}, CENTRE{"pattern_centre"};

    /** Works in a view and on what is selected there. All must live longer. */
    SketchPattern(Project &project, SketchPicks &picks, Viewport &viewport, QObject *parent);

    bool has(const QString &tool) const override { return tool == TOOL; }
    QString active() const override { return m_tool; }
    void use(const QString &tool, const SketchSelected &selected) override;
    void switchOff() override { end(); }
    bool escape() override;
    bool enter() override;
    bool hasBegun() const override { return m_tool == TOOL && !m_chosen.isEmpty(); }
    QString hint() const override;
    void setSketch(const std::optional<SketchState> &sketch) override;
    bool takesSelection() const override { return true; }

    /** The pattern that all of some shapes belong to, originals or copies, as the view `sketch` has it; empty when there is none. */
    QJsonObject patternOf(const QStringList &shapes) const;
    /** Changes a pattern in one step of undo. Says why it could not; empty when it did. */
    QString change(const QString &pattern, QJsonObject args);
    /** Lets the member click the line or the point for a pattern: one of the three picks. `with` is changed together with it. */
    void pick(QLatin1StringView what, const QString &pattern, const QJsonObject &with = {});
    /** Whether a click is awaited for a pattern that is there. */
    bool isPicking() const { return !m_tool.isEmpty() && m_tool != TOOL; }
    /** Makes all copies of a pattern shapes of their own, or takes them away; the originals stay. */
    void breakAll(const QString &pattern);
    void remove(const QString &pattern);
    /** Adds Break link and what goes with it to the menu of the shapes that are selected, when copies are among them (C8). */
    void addTo(QMenu &menu);

    void hover(const std::optional<QPointF> &at) override;
    bool press(const QMouseEvent &event, bool twice) override;
    bool release(const QMouseEvent &event) override;
    void draw(render::View &view, const ViewColours &colours) override;

private:
    bool end();
    bool send(const QString &command, QJsonObject args, const QString &group);
    void create();
    void breakSelected();
    void take(const SketchItem &item);

    Project &m_project;
    SketchPicks &m_picks;
    Viewport &m_viewport;
    std::optional<SketchState> m_sketch;
    QString m_tool;
    QStringList m_chosen; ///< The shapes to repeat, while the tool is on.
    QString m_pattern;    ///< What a pick is for.
    QJsonObject m_with;
    std::optional<SketchItem> m_lit;
    std::optional<QPointF> m_pressed;
};
