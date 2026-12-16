/**
 * @file
 * The rules of the open sketch in words.
 */
#pragma once

#include "sketch_rules.h"

#include <QHash>
#include <QList>
#include <QPoint>
#include <QString>
#include <QStringList>
#include <QWidget>

class QLabel;
class QPushButton;
class QScrollArea;
class QVBoxLayout;
class RuleRow;

/**
 * The list in the Properties panel while a sketch is open, SCR-SKETCH-02: one sentence for each rule, under the shape that it ties,
 * with an eye that hides its mark and a bin that removes it. It lists what ties the selected shapes, or everything.
 */
class RuleList : public QWidget {
    Q_OBJECT
public:
    /** Lists these rules, which must live longer. */
    RuleList(SketchRules &rules, QWidget *parent);

    /** Shows the rules of these shapes; of all when there is none. */
    void setSelection(const QStringList &shapes);

signals:
    /** The button that shows which rules fit the selection; the point is beside it on the screen. */
    void fittingWanted(const QPoint &point);

private:
    /** What stands in the list: a heading, or a rule. */
    struct Line {
        QString heading;
        const SketchRow *row = nullptr;
    };

    void read();
    void fill();
    void step(const QString &from, int by);
    void mark();
    void more();

    SketchRules &m_rules;
    QStringList m_shapes;
    QList<Line> m_lines;
    qsizetype m_count = 0; ///< How many of them have widgets. The rest get theirs when somebody scrolls there.
    QHash<QString, RuleRow *> m_rows;
    QList<QLabel *> m_headings;
    QLabel *m_title, *m_empty;
    QPushButton *m_fitting;
    QScrollArea *m_area;
    QVBoxLayout *m_list;
    QString m_chosen;
};
