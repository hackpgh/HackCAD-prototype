/**
 * @file
 * The chips above the assembly tree that list only the parts of some processes (SCR-ASM-01.E6, R-ASM-010 C9).
 */
#pragma once

#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QWidget>

class QLabel;
class QToolButton;

/** One chip for each process in use; several can be on, and none lists everything. It changes nothing but what the owner lists. */
class ProcessPicks : public QWidget {
    Q_OBJECT
public:
    explicit ProcessPicks(QWidget *parent = nullptr);

    /** The processes in use, in any order; one that goes is no longer chosen. Sends nothing: the owner is listing. */
    void setOffered(const QSet<QString> &processes);
    /** How many are listed, and of how many. */
    void showCount(int shown, int total);
    /** Whether parts of a process are listed. */
    bool lets(const QString &process) const { return m_chosen.isEmpty() || m_chosen.contains(process); }
    /** Whether something is left out. */
    bool isOn() const { return !m_chosen.isEmpty(); }

signals:
    /** What lets() says is different. */
    void changed();

private:
    QSet<QString> m_chosen;
    QStringList m_offered;
    QList<QToolButton *> m_chips;
    QWidget *m_row;
    QLabel *m_count;
};
