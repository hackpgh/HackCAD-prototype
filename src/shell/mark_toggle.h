/**
 * @file
 * The switches in the hint bar for the marks of a sketch and for how its sizes are labelled.
 */
#pragma once

#include "settings.h"
#include "short_label.h"

#include <QList>
#include <QWidget>

class ChoiceButton;

/**
 * "Show all", "Show dimensions" and "Show none", SCR-SKETCH-01.E6. It keeps to the setting, which is the member's. Where the row it is
 * in has no room for these words beside everything else at its smallest, the count of hidden marks having shortened first, the buttons
 * say "All", "Dimensions" and "None", and their tooltips begin with their words.
 */
class MarkToggle : public QWidget {
    Q_OBJECT
public:
    explicit MarkToggle(Settings &settings, QWidget *parent = nullptr);

    /** Whether the buttons say their shorter words. */
    bool isCompact() const;
    /** How wide it is with the buttons' words. */
    int fullWidth() const;

protected:
    bool event(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    /** Chooses the words from the width of the row alone, so that they never change back and forth. */
    void fitRow();

    QList<ChoiceButton *> m_buttons;
};

/** "Guided" and "Standard", SCR-SKETCH-04.E6: how the sizes of every open sketch are labelled (R-SKT-033 C4). It keeps to the member's setting. */
class StyleToggle : public QWidget {
    Q_OBJECT
public:
    explicit StyleToggle(Settings &settings, QWidget *parent = nullptr);
};

/**
 * "14 marks hidden at this zoom", SCR-SKETCH-01.E14: how many marks the view leaves out while the sketch is small on screen (R-SKT-046 C6).
 * It is there only while some are, left of the mark filter, and is read out with the status. Where the hint bar has no room for the
 * words it says "14 hidden", and the tooltip says the rest; it never takes the room the mark filter needs.
 */
class HiddenMarks : public ShortLabel {
    Q_OBJECT
public:
    explicit HiddenMarks(QWidget *parent = nullptr);

    /** Says how many there are now; nothing for none. */
    void showCount(int count);
    int count() const { return m_count; }
    /** The words it shows: all of them, or the short form when they do not fit. */
    QString shownWords() const;

    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
    QString tip() const override;

private:
    QString shortWords() const;

    int m_count = 0;
};
