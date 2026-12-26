/**
 * @file
 * The side from which the shape of a library part is taken for a sketch (R-LIB-019).
 */
#pragma once

#include "apart_reader.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QWidget>

#include <array>
#include <optional>

class Project;
class QAbstractButton;
class QButtonGroup;
class QCheckBox;
class QEvent;
class QLabel;
class QToolButton;

/** How a shape is taken from a part: the size, the side it is seen from, and whether its inner edges come along (R-LIB-019 C9). */
struct ShapeChoice {
    QString size; ///< Empty for the size that the library shows.
    QString side = QStringLiteral("top"); ///< `top`, `front` or `side`.
    bool inner = false;
};

/** The shape of a library part, as the core gave it: what the commands add_part_shape and show_part_shape are given, and its lines. */
struct PartShape {
    QJsonObject part; ///< Its file, its size and its changed settings.
    QString name;     ///< Such as "Hex nut (metric) M3".
    QString side;
    bool inner = false;
    QJsonArray entities; ///< Its lines, with the point it is held by at 0,0.
};

/**
 * "Seen from": Top, Front and Side with a picture of the outline each, and the tick "With inner edges" (SCR-LIB-01.E9,
 * DLG-SKETCH-05.E3). The shapes are made beside the window, as a large profile takes half a second; until they are known none can be
 * used. A side without a shape is grey, with the core's reason as its hover text (C10).
 */
class SeenFrom : public QWidget {
    Q_OBJECT
public:
    /** The project must live longer; nothing is asked before ask(). */
    explicit SeenFrom(Project &project, QWidget *parent = nullptr);

    /** Wants the shapes of a part for an open sketch: `part` is its file, its size and its changed settings. */
    void ask(const QString &sketch, const QJsonObject &part, const QString &side, bool inner);
    /** Wants nothing any more. */
    void forget();
    /** The side chosen, or the one that is shown in its place because it has no shape. */
    QString side() const { return m_side; }
    /** Whether the inner edges are wanted. */
    bool inner() const;
    /** The shape chosen; none while it is not known, or when there is none. */
    std::optional<PartShape> shape() const;
    /** The sides as the core last gave them for this part; empty before that. */
    const QJsonObject &sides() const { return m_sides; }
    /** The buttons and the tick that can be used now, in their order. */
    QList<QAbstractButton *> buttons() const;

signals:
    /** Another shape is chosen, or none is known now. */
    void changed();
    /** The member chose another side, or set or took away the tick. */
    void chosen();

protected:
    void changeEvent(QEvent *event) override;

private:
    void read();
    void take(const QJsonObject &answer);
    void showSides();
    void drawPictures();

    std::array<QToolButton *, 3> m_buttons{}; ///< In the order of the sides.
    QButtonGroup *m_group;
    QCheckBox *m_inner;
    QLabel *m_note; ///< That the shape is held as one, or why there is none.
    QString m_side;
    QJsonObject m_wanted;                ///< What is asked for; empty for nothing.
    std::optional<QJsonObject> m_answer; ///< What the core gave for it; none while it is awaited.
    QJsonObject m_sides;                 ///< The sides as they are shown, which stay while the same part is read again.
    bool m_waits = false;                ///< The core could not be asked, and is asked again when the project has changed.
    ApartReader m_reader; // the last, so that its thread ends before the rest goes
};
