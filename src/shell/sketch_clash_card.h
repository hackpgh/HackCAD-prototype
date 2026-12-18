/**
 * @file
 * The question what to do about a rule that cannot hold beside the others.
 */
#pragma once

#include "floating_card.h"
#include "sketch_rules.h"

#include <QList>
#include <QPushButton>
#include <QSize>
#include <QString>

class QAbstractButton;
class QLabel;
class QMenu;

/** A button with as many lines of text as it needs, as it says all that it does. */
class SentenceButton : public QPushButton {
    Q_OBJECT
public:
    SentenceButton();

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int width) const override;

protected:
    void changeEvent(QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    int arrowRoom() const;
};

/**
 * The card "These rules disagree", DLG-SKETCH-03, for SketchRules::question(): what fights what, and a button for each way out that
 * says what it does. Whoever has it puts it beside the red items; it is no window, so the view can still be turned.
 */
class SketchClashCard : public FloatingCard {
    Q_OBJECT
public:
    /** A hidden card over a view. The rules must live longer. `needsWindow`: over a picture that is drawn into the view's own window. */
    SketchClashCard(SketchRules &rules, QWidget &view, bool needsWindow);

    /** Takes the texts of the question that there is now. */
    void read();
    /** Takes the ways that were looked for beside the window, where the focus is. */
    void readWays();
    /** How large it is in a view of a size, with all its texts in full. */
    QSize sizeIn(const QSize &room);
    /** Takes the focus, on the way out that changes nothing, and says what it is about. */
    void enter();

signals:
    /** The pointer or the focus is on a way to keep the new rule, by its number; -1 for none. */
    void previewed(int way);

protected:
    QList<QAbstractButton *> buttons() const override;
    QColor lineColour() const override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void write();

    SketchRules &m_rules;
    QLabel *m_title, *m_why, *m_looking;
    SentenceButton *m_new, *m_old, *m_measure;
    QPushButton *m_others;
    QMenu *m_menu;
};
