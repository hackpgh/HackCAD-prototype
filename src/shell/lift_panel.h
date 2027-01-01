/**
 * @file
 * The panel that compares the springs of a lift mechanism with the weight on them (DLG-MOTION-06).
 */
#pragma once

#include "assembly_tool.h"
#include "widget_forwards.h"

#include <QFrame>
#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QString>

#include <utility>

class SentenceButton;
class WrappedLabel;

/** The range of the springs as a band, with a mark where the weight is. It says nothing to screen readers, as the words beside it do. */
class LiftBar : public QWidget {
    Q_OBJECT
public:
    explicit LiftBar(QWidget *parent = nullptr);

    /** Shows the result of a check; without colours and mark when there is none, or it is not about the assembly as it is now. */
    void show(const QJsonObject &check, bool isCurrent);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    double m_from = 0, m_to = 0, m_least = 0, m_most = 0;
    bool m_hasResult = false;
};

/** The sign of a result: a check mark, a circle or a triangle with an exclamation mark, and nothing without a result. */
class LiftSign : public QWidget {
    Q_OBJECT
public:
    explicit LiftSign(QWidget *parent = nullptr);

    /** `good`, `poor`, `bad`, or anything else for no sign. */
    void show(const QString &result);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_result;
};

/** A frame in the colour of the result. */
class LiftBox : public QFrame {
    Q_OBJECT
public:
    explicit LiftBox(QWidget *parent = nullptr);

    /** As LiftSign::show(). */
    void show(const QString &result);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_result;
};

/** Shows one check of the view `lift_checks`. It changes nothing itself. */
class LiftPanel : public AssemblyToolPanel {
    Q_OBJECT
public:
    explicit LiftPanel(QWidget *parent = nullptr);

    /** What the panel needs beside the check. */
    struct Shown {
        QJsonObject check;
        bool isCurrent = false;  ///< It is about the assembly as it is now; otherwise no result is shown.
        bool isPounds = false;   ///< Weights are typed in lb.
        bool canReplace = false; ///< The library has been read.
        QList<std::pair<QString, QString>> parts; ///< Those whose weight can be typed, each with its ID and its name.
    };
    void show(const Shown &shown);
    void enter() override;
    /** What is read out when the result changes. */
    const QString &spoken() const { return m_spoken; }

signals:
    /** The suggested mechanism is to take the place of this one. */
    void replaceWanted();
    /** A part weighs so many kg; 0 for what its material says. */
    void weighed(const QString &part, double kg);

private:
    void showRules(const QJsonArray &rules);
    void showWeights(const Shown &shown);
    void setWeight();

    QLabel *m_lifted, *m_result, *m_problem;
    WrappedLabel *m_mechanism, *m_numbers, *m_words, *m_caution, *m_example, *m_note, *m_counted, *m_notes;
    LiftBar *m_bar;
    LiftSign *m_picture;
    LiftBox *m_box;
    SentenceButton *m_replace;
    QWidget *m_suggestion, *m_rules, *m_weights;
    QJsonArray m_shownRules;
    QComboBox *m_part;
    QDoubleSpinBox *m_weight;
    QPushButton *m_set, *m_close;
    QFormLayout *m_form, *m_foot;
    QString m_spoken;
    bool m_isPounds = false;
};
