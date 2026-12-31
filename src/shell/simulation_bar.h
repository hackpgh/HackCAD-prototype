/**
 * @file
 * The time line of a simulated machining job under the view, with what plays it (SCR-CAM-03 E1, E2).
 */
#pragma once

#include "simulated_job.h"
#include "simulation_player.h"

#include <QList>
#include <QWidget>

#include <optional>

class QButtonGroup;
class QPushButton;
class ShortLabel;

/** One line for the whole job, divided by setup and operation, with a mark for each finding. A drag goes to any moment. */
class SimulationScrubber : public QWidget {
    Q_OBJECT
public:
    explicit SimulationScrubber(SimulationPlayer &player, QWidget *parent = nullptr);

    /** Where a moment is on the line, in pixels from the left edge. */
    double placeOf(double seconds) const;
    /** The moment at a place. */
    double momentAt(double x) const;
    /** What a screen reader says of the shown moment: its operation, its setup and the time. */
    QString spoken() const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    /** The mark of a finding was clicked, by its place in the list. */
    void findingWanted(int finding);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    bool event(QEvent *event) override;

private:
    /** A piece of the line that is an operation. */
    struct Piece {
        const SimulatedOperation *operation;
        double left, right;
    };
    QList<Piece> pieces() const;
    std::optional<int> findingAt(const QPointF &at) const;
    void tell();

    SimulationPlayer &m_player;
    QString m_told; ///< The operation that was read out last.
};

/** The scrubber over the buttons that play, and what is shown now. */
class SimulationBar : public QWidget {
    Q_OBJECT
public:
    explicit SimulationBar(SimulationPlayer &player, QWidget *parent = nullptr);

    SimulationScrubber &scrubber() const { return *m_scrubber; }
    /** "Setup A · 2 Pocket · 8:45". */
    QString shown() const;

private:
    void refresh();

    SimulationPlayer &m_player;
    SimulationScrubber *m_scrubber;
    QPushButton *m_play, *m_step;
    QButtonGroup *m_speeds;
    ShortLabel *m_place;
};
