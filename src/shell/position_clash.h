/**
 * @file
 * The card about a rule that cannot hold beside the others of an assembly (SCR-ASM-04 E5).
 */
#pragma once

#include "clash_card.h"

#include <QObject>
#include <QPointer>
#include <QRect>
#include <QStringList>

class AssemblyWork;
class Viewport;

/** Shows the card of the sketches in the 3D view, beside the parts that it is about, until it is answered or dropped. */
class PositionClash : public QObject {
    Q_OBJECT
public:
    /** Works in a view; both must live longer. */
    PositionClash(const AssemblyWork &work, Viewport &view, QObject *parent);
    ~PositionClash() override;

    /** Asks about parts, given by their paths. */
    void ask(const ClashQuestion &question, const QStringList &about);
    /** Takes the card away without an answer. */
    void drop();
    bool isAsking() const { return !m_card.isNull(); }

signals:
    /** The new rule shall hold instead of those of a way, by its number. */
    void wayKept(int way);
    /** Everything stays as it was. */
    void oldKept();
    /** The new rule shall only be in the list, turned off. */
    void measureWanted();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void place();

    const AssemblyWork &m_work;
    Viewport &m_view;
    QPointer<ClashCard> m_card; ///< In the view. Made for each question, so that no hidden one is found beside that of the sketches.
    QStringList m_about;
    QRect m_place;
};
