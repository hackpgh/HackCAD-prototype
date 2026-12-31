/**
 * @file
 * The question what to do about a rule that cannot hold beside the others.
 */
#pragma once

#include "clash_question.h"
#include "floating_card.h"
#include "sentence_button.h"

#include <QList>
#include <QPushButton>
#include <QSize>
#include <QString>

class QAbstractButton;
class QLabel;
class QMenu;
class WrappedLabel;

/**
 * The card "These rules disagree", DLG-SKETCH-03 and SCR-ASM-04 E5, for a ClashQuestion: what fights what, and a button for each way out that
 * says what it does. Whoever has it puts it beside the red items; it is no window, so the view can still be turned.
 */
class ClashCard : public FloatingCard {
    Q_OBJECT
public:
    /** A hidden card over a view. `needsWindow`: over a picture that is drawn into the view's own window. */
    ClashCard(QWidget &view, bool needsWindow);

    /** Takes the texts of a question. */
    void ask(const ClashQuestion &question);
    /** Takes only its ways, which were looked for beside the window; the focus stays where it is. */
    void askWays(const ClashQuestion &question);
    /** How large it is in a view of a size. In a low view a sentence that names nothing to point at leaves out its end; its tooltip has it all. */
    QSize sizeIn(const QSize &room);
    /** Takes the focus, on the way out that changes nothing, and says what it is about. */
    void enter();

signals:
    /** The pointer or the focus is on a way to keep the new rule, by its number; -1 for none. */
    void previewed(int way);
    /** A way to keep the new rule was chosen, by its number. */
    void wayKept(int way);
    /** Everything stays as it was. */
    void oldKept();
    /** The new size shall only measure. */
    void measureWanted();
    /** The pointer is on a rule in the sentence, by its ID; empty when it left it. */
    void pointedAt(const QString &rule);

protected:
    QList<QAbstractButton *> buttons() const override;
    QColor lineColour() const override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void showWays();
    void write();

    ClashQuestion m_question;
    QLabel *m_title, *m_why, *m_looking;
    WrappedLabel *m_plain; ///< Instead of m_why, for a sentence with nothing to point at.
    SentenceButton *m_new, *m_old, *m_measure;
    QPushButton *m_others;
    QMenu *m_menu;
};
