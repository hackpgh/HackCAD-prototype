/**
 * @file
 * Which steps of the active tool are done (R-TYPE-013 C3).
 */
#pragma once

#include "tool_guide.h"

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QSet>

#include <functional>
#include <optional>

class ToolRegister;
class WorkspaceModes;
class QWidget;

/**
 * Follows the steps of the active tool. A pick is done when the mode of the tool says so; a step about fields is done once the
 * member has set one of them and all that are shown can be used. The member sets a field by typing, choosing, or dragging a handle in
 * the view; a value that the tool filled in by itself ticks nothing. A tool never asks this: an open step holds nothing back (C4).
 */
class StepTracker : public QObject {
    Q_OBJECT
public:
    /** A step as it is now. */
    struct State {
        QString text;
        bool isDone = false;

        bool operator==(const State &) const = default;
    };

    /** The rows are looked for in `properties`; `touched` is called when the member sets a field, or the tool shows or hides one. All must live longer. */
    StepTracker(const ToolRegister &tools, const WorkspaceModes &modes, QWidget &properties, std::function<void()> touched, QObject *parent);

    /** Reads the state of the tool again. */
    void refresh();
    /** The steps of the active tool, without those whose fields the tool does not show for what was chosen; empty for a tool of one step. */
    const QList<State> &steps() const { return m_states; }
    /** The help of the active tool as it is written. */
    const ToolGuide &guide() const { return m_guide; }
    /** The first step that is open; -1 when none is. */
    int current() const;
    /** Whether the first open step is a pick, which the tool waits for. */
    bool waitsForPick() const;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QWidget *rowOf(const QString &name);
    void watch(QWidget &row);
    void listen(QWidget &control);
    void touch(const QWidget &control);
    void tell();
    std::optional<bool> pickOf(const QString &what) const;
    bool isSet(const GuideStep &step);

    const ToolRegister &m_tools;
    const WorkspaceModes &m_modes;
    QWidget &m_properties;
    std::function<void()> m_touched;
    QString m_tool;
    ToolGuide m_guide;
    QHash<QString, QPointer<QWidget>> m_rows;
    QSet<QString> m_set; ///< The rows that the member has set since the tool was started.
    QSet<const QObject *> m_watched;
    QList<State> m_states;
    bool m_waitsForPick = false, m_isTold = false;
};
