/**
 * @file
 * The Used by strip (R-HIST-014, SCR-MODEL-04 E4 E5 S2 S3 S6): while a sketch is open, the steps built on it, one chip each.
 */
#pragma once

#include <QFrame>
#include <QList>
#include <QPushButton>
#include <QString>
#include <QStringList>
#include <QTimer>

class Project;
class QLabel;
class QHBoxLayout;
class QToolButton;
struct HistoryPart;

/** A chip of one step: its name, red with a triangle when it failed (S2), grey when not built, and a turning wheel while it is built (S3). */
class UsedByChip : public QPushButton {
    Q_OBJECT
public:
    enum class State { Built, Failed, NotBuilt };

    UsedByChip(const QString &step, const QString &name, QWidget *parent = nullptr);
    const QString &step() const { return m_step; }
    State state() const { return m_state; }
    /** How it stands, and why it failed. */
    void setState(State state, const QString &reason);
    /** Whether its step is being built again; a small wheel turns then (C5). */
    void setBusy(bool busy);
    bool isBusy() const { return m_wheel.isActive(); }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_step, m_name;
    State m_state = State::Built;
    QTimer m_wheel;
    int m_turn = 0;
};

/**
 * "Used by" and a chip for each step that is built on the open sketch, directly or through other steps, in the order of the history
 * (C1). A click on a chip asks for its step (C2). The chips that do not fit are behind "+n", which lists them (C6); the reason of the
 * first failed step stands after the chips (C3).
 */
class UsedByStrip : public QFrame {
    Q_OBJECT
public:
    explicit UsedByStrip(Project &project, QWidget *parent = nullptr);

    /** Shows the steps built on this sketch, or hides the strip when there are none or the sketch is empty. */
    void showFor(const QString &sketch);
    const QString &sketch() const { return m_sketch; }
    /** The IDs of the steps, in the order of the history. */
    QStringList steps() const;
    const QList<UsedByChip *> &chips() const { return m_chips; }
    /** "+n", with the steps whose chips do not fit in its menu; hidden when all fit. */
    QToolButton &more() const { return *m_more; }
    /** How many chips can be seen. */
    int shown() const;

    /** The steps that are built on `step`, directly or through others, in the order of the history of its part. */
    static QStringList builtOn(const QList<HistoryPart> &parts, const QString &step);

signals:
    void stepWanted(const QString &step);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void read();
    void readState();
    void fit();

    Project &m_project;
    QString m_sketch;
    QHBoxLayout *m_chipRow;
    QList<UsedByChip *> m_chips;
    QToolButton *m_more;
    QLabel *m_reason;
};
