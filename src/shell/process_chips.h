/**
 * @file
 * How each process of a body looks: a word, a picture and a colour, and the chip with them (R-FAB-001 C6, SCR-WOOD-09.E1).
 */
#pragma once

#include <QColor>
#include <QIcon>
#include <QPalette>
#include <QString>
#include <QStringList>
#include <QToolButton>

/** The seven processes as the core names them, in the order in which a member reads them. */
const QStringList &processNames();
/** The word on the chip, such as "laser" or "CNC". */
QString processWord(const QString &process);
/** What the process means, as the menu says it: "Laser cut or engraved from sheet". */
QString processLine(const QString &process);
/** The name of a group in the export by process, such as "3D print"; `electronics` has one too. */
QString processGroup(const QString &process);
/** The colour of the word, which can be read on the ground of a window and of a list; the colour of the text in high contrast. */
QColor processColour(const QString &process, const QPalette &palette);
/** The picture of a process, 14 by 14 at 100 %, in the colours of a widget. */
QIcon processIcon(const QString &process, const QWidget &shownOn);

/** The process of a body in a frame, as a picture and a word in its colour; a click is for the owner to answer. */
class ProcessChip : public QToolButton {
    Q_OBJECT
public:
    explicit ProcessChip(QWidget *parent = nullptr);

    /** The body, and its process now. */
    void showProcess(const QString &body, const QString &process);
    const QString &body() const { return m_body; }
    const QString &process() const { return m_process; }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_body, m_process;
};
