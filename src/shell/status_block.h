/**
 * @file
 * The status block: what in the 3D view is not simply part of the model, in the lower right corner (R-VIEW-005).
 */
#pragma once

#include "workspace_mode.h"

#include <QList>
#include <QObject>
#include <QPoint>
#include <QPointer>
#include <QString>
#include <QTimer>

#include <functional>
#include <vector>

class FloatingCard;
class QAbstractButton;
class QAction;
class QVBoxLayout;
class SketchMode;
class SteadyScrollArea;

/**
 * SCR-SHELL-08: a pill with a count for every kind of thing to report, such as "2 REF · 2 free", and over it, while it is expanded, a
 * list of them. The block knows no kind itself: another part of the app adds a Source, with a section of the list if it has one.
 * Without anything to report there is no block.
 *
 * A click on the pill or B expands it, and the member's settings keep that choice for the next project. It collapses by itself when the
 * pointer leaves it or another tool is used, which is no choice.
 */
class StatusBlock : public QObject, public WorkspaceMode {
    Q_OBJECT
public:
    /** How long the pointer may be off the block before it collapses, in milliseconds: time to go from the pill to the list. */
    static constexpr int LEAVE = 150;

    /** How many there are of one kind. Those of which there are none are left out. */
    struct Count {
        int count;
        QString text;   ///< On the pill, such as "2 free".
        QString spoken; ///< For screen readers, such as "2 free parts".
    };
    /** What a part of the app reports. */
    struct Source {
        std::function<QList<Count>()> counts; ///< Asked on every refresh(), so it must be cheap.
        QWidget *section = nullptr; ///< Its part of the list, shown while it counts something; the block takes it over.
    };

    /** Builds the block in the view of the host and joins its list. The sketch mode must live longer. */
    StatusBlock(const ModeHost &host, const SketchMode &sketch);
    ~StatusBlock() override;

    /** Adds what a part of the app reports, after what is there, for as long as `owner` lives. */
    void add(QObject &owner, Source source);
    /** Asks every source again; a source calls it when its counts or its section are different. */
    void refresh();

    /** Whether the list is open, or will be as soon as there is one. */
    bool isExpanded() const { return m_isExpanded; }
    /** The lowest that something may reach that stands over the block in the corner of the view (UXR-SHELL-007). */
    int top() const;
    /** SCR-SHELL-08.E1, hidden while there is nothing to report. */
    QAbstractButton &pill() const;
    /** The list over the pill, hidden while it is collapsed. */
    QWidget &panel() const;

    QList<ModeMenuItem> menuItems() const override;
    void projectStarted() override;

signals:
    /** top() may be different. */
    void moved();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct Entry {
        QObject *owner;
        std::function<QList<Count>()> counts;
        QPointer<QWidget> section;
    };

    void toggle();
    void collapse();
    void show();
    void place();
    void followTool();
    void forget(const QObject *owner);

    Settings &m_settings;
    Viewport &m_view;
    const SketchMode &m_sketch;
    QAction *m_action;
    QPointer<QAbstractButton> m_pill;
    QPointer<FloatingCard> m_panel;
    SteadyScrollArea *m_area;
    QWidget *m_list; ///< What m_area scrolls: the sections.
    QVBoxLayout *m_sections;
    std::vector<Entry> m_sources;
    QString m_spoken; ///< The counts, for screen readers.
    QString m_tool;   ///< The tool of the open sketch.
    QTimer m_leave;
    QPoint m_shrunkAt; ///< Where the pointer was when the list became shorter, which is not the pointer leaving it.
    bool m_isExpanded = false, m_hasList = false, m_isEntered = false, m_hasShrunk = false;
};
