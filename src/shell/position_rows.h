/**
 * @file
 * The rules that position the parts of an assembly, as a list in words (SCR-ASM-04 E3).
 */
#pragma once

#include "placement_list.h"

#include <QList>
#include <QString>
#include <QWidget>

class QPushButton;
class QVBoxLayout;

/** One row for each rule: what it says, in red when it needs somebody, and buttons to change it, turn it off or delete it. */
class PositionRows : public QWidget {
    Q_OBJECT
public:
    explicit PositionRows(QWidget *parent = nullptr);

    /** Lists these; rows that say the same as before stay, with the focus. */
    void show(const QList<const PlacementList::Placing *> &placings);

signals:
    /** Edit was chosen for a rule. */
    void editWanted(const QString &placing);
    /** Pick again was chosen for a rule whose target is gone. */
    void pickAgainWanted(const QString &placing);
    /** Turn off or Turn on was chosen. */
    void offWanted(const QString &placing, bool isOff);
    /** Delete was chosen. */
    void deleteWanted(const QString &placing);

protected:
    void changeEvent(QEvent *event) override;

private:
    /** What a row shows. */
    struct Row {
        QString id, words, problem;
        bool isOff = false, isLost = false;
        bool operator==(const Row &) const = default;
    };
    QWidget *rowFor(const Row &row);

    QList<Row> m_shown;
    QVBoxLayout *m_layout;
};
