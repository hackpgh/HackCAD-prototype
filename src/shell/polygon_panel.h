/**
 * @file
 * The Polygon section of the right panel: the number of sides, the width and the angle of the selected polygon (R-SKT-052,
 * R-SKT-058).
 */
#pragma once

#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <optional>

class Project;
class QLabel;
class QLineEdit;
class QMenu;
class QToolButton;
class SketchRules;
class ValueField;

/**
 * SCR-SKETCH-02.E8, in the Properties panel below the Name field and above the Constraints list: while one polygon is selected
 * in an open sketch and no tool is on, its number of sides, with − and + buttons, its width from corner to corner, and the angle
 * of its first corner with the button Turn, which turns it by half the angle between two corners (I7). A new
 * number of sides redraws the polygon around the same centre (I4); a line under the fields says how many rules went with the
 * sides that were removed (S6) or why a number is refused (S5), until the selection changes. While a
 * rule sets the direction of the polygon, its angle is grey and the line below names that rule (S8).
 */
class PolygonPanel : public QWidget {
    Q_OBJECT
public:
    /** The panel of the rules of the open sketch changes the width; both must live longer than this. */
    PolygonPanel(Project &project, SketchRules &rules, QWidget *parent = nullptr);

    /**
     * Shows the polygon that the selected entities of the sketch belong to, or hides the section when they are not one polygon,
     * when no sketch is open (`sketch` empty) or when a tool is on.
     */
    void select(const QString &sketch, const QStringList &entities, bool toolOn);

    /** Adds Turn polygon… to the menu of an entity of the open sketch, when it is a side of a polygon (R-SKT-058 C8). */
    void addTo(QMenu &menu, const QString &entity);

signals:
    /** The sides of a polygon are to be selected. */
    void sidesWanted(const QStringList &lines);

protected:
    bool eventFilter(QObject *object, QEvent *event) override;

private:
    void read();
    void enterSides();
    void step(int by);
    void changeSides(int sides);
    void changeWidth(const QString &formula);
    void changeAngle(const QString &formula);
    void holdAngle();
    void turn();
    bool sendTurn(const QString &formula);
    void focusAngle();
    std::optional<QJsonObject> polygonOf(const QStringList &entities) const;
    void say(const QString &text);

    Project &m_project;
    SketchRules &m_rules;
    QString m_sketch;
    QStringList m_entities;
    QString m_circle;   ///< The construction circle of the polygon shown; empty while there is none.
    QString m_rule;     ///< The diameter that gives its width; empty when none does.
    QString m_formula;  ///< What the width field shows.
    QString m_angleRule;    ///< The size that holds its angle; empty when it is free.
    QString m_angleFormula; ///< What the angle field shows.
    int m_count = 0;    ///< The number of sides shown.
    bool m_busy = false; ///< A change is under way: the field that loses the focus to it changes nothing.
    QLineEdit *m_sides;
    ValueField *m_width, *m_angle;
    QToolButton *m_turn;
    QLabel *m_held; ///< The rule that sets its direction.
    QLabel *m_message;
};
