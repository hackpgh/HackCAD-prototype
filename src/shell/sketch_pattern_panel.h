/**
 * @file
 * The Sketch pattern section of the right panel: how many copies, how far apart, which way or around what (R-SKT-014).
 */
#pragma once

#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QWidget>

#include <array>
#include <optional>

class Project;
class QCheckBox;
class QComboBox;
class QLabel;
class SketchPattern;
class SketchRules;
class ValueField;
struct SketchState;

/**
 * SCR-SKETCH-02.E10, in the Properties panel below the Name field: while everything that is selected in an open sketch belongs to one
 * pattern, its originals or its copies, the kind of the pattern, its counts and spacings with one or two directions, or its centre and
 * total angle, and the buttons that break all links or take the copies away. Each change is one step of undo.
 */
class SketchPatternPanel : public QWidget {
    Q_OBJECT
public:
    /** The tool of the open sketch makes the changes and the picks, and the rules know the names of its shapes; all must live longer. */
    SketchPatternPanel(Project &project, SketchPattern &patterns, const SketchRules &rules, QWidget *parent = nullptr);

    /** Shows the pattern of the shapes that are selected, or hides the section when there is none or another tool is on. */
    void select(const std::optional<SketchState> &sketch, const QStringList &shapes, bool toolOn);

private:
    /** A value of the pattern, by the name that the command has for it. */
    struct Field {
        QString key;
        QLabel *name;
        ValueField *value;
        QString shown; ///< What it was given last.
    };
    /** A direction: along an axis of the sketch or a line of it. */
    struct Way {
        QLabel *name;
        QComboBox *box;
    };
    enum Value { Count, Spacing, SecondCount, SecondSpacing, Total, Values };

    Field makeField(const QString &key, const QString &kind, const QString &name, const QString &spoken, const QString &tip);
    Way makeWay(const QString &name, const QString &spoken, const char *object);
    void showWay(const Way &way, const QString &line, double angle);
    void chooseWay(bool second);
    void chooseCentre();
    void chooseKind();
    void change(const QJsonObject &args);
    void enter(Value which, const QString &formula);
    void read();
    void say(const QString &text);

    Project &m_project;
    SketchPattern &m_patterns;
    const SketchRules &m_rules;
    QString m_sketch;
    QStringList m_shapes;
    QJsonObject m_pattern; ///< As the view `sketch` has it; empty while none is shown.
    double m_x = 0, m_y = 0; ///< The point that the sketch counts from.
    QLabel *m_title;
    QComboBox *m_kind, *m_centre;
    QLabel *m_centreName;
    Way m_first, m_second;
    std::array<Field, Values> m_fields;
    QCheckBox *m_two;
    QLabel *m_message;
    QString m_said; ///< Why the last change was refused, until something else is selected or changed.
};
