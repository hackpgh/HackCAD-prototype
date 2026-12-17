/**
 * @file
 * The card that says what is wrong with a step and offers the ways out.
 */
#pragma once

#include "floating_card.h"
#include "repair_state.h"

#include <QFrame>
#include <QPointer>
#include <QList>
#include <QRect>
#include <QSize>
#include <QString>

class QAbstractButton;
class QBoxLayout;
class QLabel;
class QPushButton;
class QToolButton;
class SentenceButton;
class SteadyScrollArea;
class WrappedLabel;

/** "‹ 2 of 5 ›": goes through a few things, one at a time. Hidden when there is only one. */
class Pager : public QWidget {
    Q_OBJECT
public:
    /** `previous` and `next` say what the buttons do. */
    Pager(const QString &previous, const QString &next);

    /** Starts at the first of so many things. */
    void setCount(int count);
    int at() const { return m_at; }
    /** Goes on by so many, and round at the ends. */
    void step(int by);
    QList<QAbstractButton *> buttons() const;

signals:
    void moved();

private:
    void write();

    int m_count = 0, m_at = 0;
    QToolButton *m_previous, *m_next;
    QLabel *m_text;
};

/**
 * The error coach, DLG-MODEL-01: the cause in plain words, what the step misses, one at a time, the closest match for it, and a button
 * for each way out. It is no window, so the view can still be turned.
 */
class RepairCard : public FloatingCard {
    Q_OBJECT
public:
    /** A hidden card over a view. `needsWindow`: over a picture that is drawn into the view's own window. */
    RepairCard(QWidget &view, bool needsWindow);

    /** Shows a step. Of the same step as before, the same missing part stays in front. `undo` is what undo would take back; empty for nothing. */
    void show(const RepairState &state, const QString &undo);
    /** What the card is about. */
    const RepairState &state() const { return m_state; }
    /** The missing part in front, or null. */
    const MissingPart *missing() const;
    /** The candidate in front, or null. */
    const RepairCandidate *candidate() const;
    /** Shows whether the next click in the view picks another one. */
    void setPicking(bool on);
    /** Says something about the last click, such as why nothing came of it, until something else happens. */
    void say(const QString &text);

    /**
     * How large it is at the lower left of a view, where it keeps clear of what stands in the upper right corner. Where the view is too small
     * for all of its texts, the longest ones get fewer lines; where that is not enough, all below the title scrolls.
     */
    QSize sizeIn(const QSize &view, const QRect &corner = {});
    /** Takes the focus and says what it is about. */
    void enter();

signals:
    /** Another missing part or candidate is in front. */
    void moved();
    /** The candidate in front is the right one. */
    void accepted();
    /** Another one is to be picked in the view, or not any more. */
    void pickWanted(bool on);
    /** The shape is to stay as it is and follow nothing. */
    void letGo();
    void editWanted();
    /** The step is to be switched off, so that the later ones are built without it (DLG-MODEL-01.E5). */
    void suppressWanted();
    void undoWanted();
    void closeWanted();

protected:
    QList<QAbstractButton *> buttons() const override;
    QColor lineColour() const override;
    /** Left and Right go round the buttons, Up and Down through the candidates. */
    bool arrowKey(int key) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void writePart();
    void colour();
    void announce(const QString &text);
    void bringIntoView(QWidget *part);
    void arrange(int lines, bool isNarrow);
    int leastWidth() const;
    int heightIn(int width) const;

    RepairState m_state;
    QLabel *m_sign;
    WrappedLabel *m_title, *m_cause, *m_what, *m_match, *m_said;
    QToolButton *m_close;
    SteadyScrollArea *m_area; ///< All below the title.
    QPointer<QWidget> m_inView; ///< What was used or said last, which stays in view when the card gets another size.
    QBoxLayout *m_ways = nullptr, *m_last = nullptr;   ///< The two rows of buttons.
    QBoxLayout *m_aboutWhat = nullptr, *m_aboutMatch = nullptr; ///< A text and the pager beside it.
    QFrame *m_box; ///< About the missing part in front.
    Pager *m_parts, *m_candidates;
    SentenceButton *m_use, *m_pick, *m_letGo, *m_edit, *m_suppress, *m_undo;
};
