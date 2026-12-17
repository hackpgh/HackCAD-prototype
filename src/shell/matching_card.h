/**
 * @file
 * The question whether the regions of the same shape are picked too.
 */
#pragma once

#include "floating_card.h"

#include <QList>
#include <QPoint>
#include <QString>
#include <QStringList>

class QAbstractButton;
class QLabel;
class QPushButton;

/**
 * The card "Select the matching one too?" of SCR-MODEL-05.S5 (R-FEAT-004 C2): beside the pointer, with Yes and No. It is no window,
 * so the view can still be turned; whoever has it closes it when somebody picks another region, drags or types (C3).
 */
class MatchingCard : public FloatingCard {
    Q_OBJECT
public:
    /** A hidden card over a view. `needsWindow`: over a picture that is drawn into the view's own window. */
    MatchingCard(QWidget &view, bool needsWindow);

    /** Asks about these regions, with the card beside a point of the view, clear of its edges. */
    void ask(const QStringList &regions, const QPoint &at);
    /** The regions it asks about; empty while it is hidden. */
    const QStringList &regions() const { return m_regions; }
    /** Hides it, with no answer. */
    void close();

signals:
    /** Yes: these regions are picked too. */
    void accepted(const QStringList &regions);

protected:
    QList<QAbstractButton *> buttons() const override;
    QColor lineColour() const override;

private:
    QStringList m_regions;
    QLabel *m_question;
    QPushButton *m_yes, *m_no;
};
