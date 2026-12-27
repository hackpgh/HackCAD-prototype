/**
 * @file
 * The picture that explains the gaps of a drawer: a cabinet with one drawer, cut through and seen from above (DLG-WOOD-01 E7).
 */
#pragma once

#include <QString>
#include <QStringList>
#include <QWidget>

/** The section with the gap of the slides, and with how a front meets the sides for the choice that is shown (R-WOOD-009 C8). */
class DrawerSection : public QWidget {
    Q_OBJECT
public:
    explicit DrawerSection(QWidget *parent = nullptr);

    /**
     * Shows one kind of fronts.
     * @param overlay whether the front covers the edges of the sides, else it lies between them
     * @param gap the words for the gap of the slides
     * @param reach those for how far the front goes over the sides, or stays off them
     */
    void show(bool overlay, const QString &gap, const QString &reach);
    /** What is written in it. */
    QStringList labels() const { return {m_gap, m_reach}; }
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    bool m_overlay = true;
    QString m_gap, m_reach;
};
