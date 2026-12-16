/**
 * @file
 * The rules that fit what is selected in a sketch, to pick one of them.
 */
#pragma once

#include <QFrame>
#include <QList>
#include <QPoint>
#include <QString>
#include <QStringList>

class QPushButton;

/**
 * The list of rules that fit, DLG-SKETCH-02. It is beside the pointer, with the best guess first and ready for Enter; a click elsewhere
 * or Esc closes it, and then nothing happens. It deletes itself.
 */
class RulePicker : public QFrame {
    Q_OBJECT
public:
    /**
     * Offers these rules in their order, by the IDs of ruleKinds().
     * @param holdsAlready whether there would be others, if the shapes did not keep to them already
     */
    RulePicker(const QStringList &rules, bool holdsAlready, QWidget *parent);

    /** Opens beside a point of the screen, and inside it. */
    void openAt(const QPoint &point);

signals:
    /** The pointer or the focus is on this one. */
    void previewed(const QString &rule);
    /** It is the one; the list is closed. */
    void chosen(const QString &rule);
    /** It was closed, with a choice or without one. */
    void closed();

protected:
    bool eventFilter(QObject *object, QEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    QStringList m_rules;
    QList<QPushButton *> m_buttons;
};
