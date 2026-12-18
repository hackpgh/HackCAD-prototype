/**
 * @file
 * The fields of the Hole tool in the properties panel (SCR-MODEL-08).
 */
#pragma once

#include "project.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QLatin1StringView>
#include <QList>
#include <QPointF>
#include <QString>
#include <QWidget>

#include <utility>

class QAbstractButton;
class QButtonGroup;
class QComboBox;
class QDoubleSpinBox;
class QFormLayout;
class QLabel;
class QPushButton;
class ValueField;

/**
 * The panel of SCR-MODEL-08: the type with a picture of its section (E1), the screw or insert of the library, searched by typing
 * (E2, A1), its sizes, free only with Custom (E3), the depth or Through (E4), the positions on the face (E5), the thread of a tapped
 * hole (E6), the length and direction of a slot (E7), a red line for what keeps the step from being added, an amber one for what is
 * worth a look (S3, S4), and OK and Cancel. It changes nothing in the project; whoever has it sends add_hole with arguments().
 */
class HolePanel : public QWidget {
    Q_OBJECT
public:
    HolePanel(Project &project, QWidget *parent);

    /** Takes the screws and inserts of the library, as the view `hole_sizes` gives them, and lists those of the type. */
    void setSizes(const QJsonArray &sizes);
    /** Whether it has the sizes of the library. */
    bool hasSizes() const { return !m_sizes.isEmpty(); }
    /** Starts again with what a new step has: a simple hole for an M3 screw, through, no position. */
    void reset();

    /** The type, as add_hole names it: "simple", "counterbore", … */
    QString kind() const;
    /** Chooses a type; the positions stay, and the screw where it exists for that type (I2). */
    void setKind(const QString &kind);
    /** The ID of the chosen size, as "M3", "insert-M3" or "custom". */
    QString size() const;
    /** Chooses a size by its ID. */
    void setSize(const QString &id);

    /** The positions, in mm on the face. */
    const QList<QPointF> &positions() const { return m_positions; }
    /** Adds a position; its X and Y stand in the fields. */
    void addPosition(const QPointF &at);
    /** Takes all positions away. */
    void clearPositions();

    /** Puts what was typed in the fields to use; false, with the focus on it, when a field has no value. */
    bool read();
    /** The arguments of add_hole without the part, the face and the positions. */
    QJsonObject arguments() const;
    /** Shows why the step cannot be added (S2); an empty text takes it away. */
    void refuse(const QString &reason);
    /** The reason it shows; empty when none. */
    QString problem() const;
    /** Shows in amber what is worth a look though the step can be added (S3, S4); empty takes it away. */
    void warn(const QString &words);
    /** The words in amber; empty when none. */
    QString warning() const;
    /** Turns OK on or off: off while the ghost is red (S2). */
    void setAcceptable(bool acceptable);
    /** Whether OK is on. */
    bool isAcceptable() const;
    /** Puts the focus on the field of the size. */
    void enter();
    /** Gives the rows their names of SCR-MODEL-08 while the tool is on, and takes them away when it ends. */
    void nameParts(bool named);

    /** A field of the sizes (E3) by its argument: "diameter", "head" or "headDepth". */
    ValueField &sizeField(const QString &name) const;
    /** The field of the depth (E4). */
    ValueField &depthField() const { return *m_depth; }

signals:
    /** The cross of the positions was clicked. */
    void clearWanted();
    /** OK, or Enter in a field. */
    void accepted();
    /** The Cancel button. */
    void cancelled();
    /** A type, a size or a field changed, or a position was added or taken out. */
    void edited();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void listSizes();
    void showSize();
    void showKind();
    void showPositions();
    void moveLast();
    QJsonObject sizeOf(const QString &id) const;

    QJsonArray m_sizes;
    QList<QPointF> m_positions;
    QButtonGroup *m_kinds;
    QComboBox *m_size, *m_depthWay, *m_thread;
    ValueField *m_diameter, *m_head, *m_headDepth, *m_depth, *m_length;
    QDoubleSpinBox *m_x, *m_y, *m_direction;
    QLabel *m_count, *m_problem, *m_warning;
    QFormLayout *m_sizesForm = nullptr;
    QPushButton *m_ok = nullptr;
    QWidget *m_fields, *m_depthRow, *m_threadRow, *m_lengthRow, *m_directionRow, *m_xyRow;
    QList<std::pair<QWidget *, QLatin1StringView>> m_parts;
    bool m_filling = false; ///< While the panel fills its own fields: they say nothing.
};
