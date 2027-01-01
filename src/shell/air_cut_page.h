/**
 * @file
 * The air-cut test in the machine setup (DLG-CAM-04 E8 and E9): the file for it, how it is run, and what somebody saw and measured.
 */
#pragma once

#include <QJsonObject>
#include <QString>
#include <QWidget>

#include <array>

class QButtonGroup;
class QCheckBox;
class QLabel;
class QLayout;
class QLineEdit;
class QPushButton;

/** Shows the test and asks what happened. It works out nothing itself: the core writes the file and judges the answers. */
class AirCutPage : public QWidget {
    Q_OBJECT
public:
    explicit AirCutPage(QWidget *parent = nullptr);

    /** Shows the state of the test for a machine: `outstanding`, `confirmed` or none, and whether a file of it is waiting for its answers. */
    void show(const QJsonObject &machine);
    /** The file that was written, with the older ones beside it, or why there is none. */
    void showSaved(const QString &folder, const QString &file, const QStringList &earlier);
    void refuse(const QString &problem);
    /** What the core made of the answers, and empties them. @param isGood the test is confirmed */
    void showOutcome(const QString &sentences, bool isGood, bool isCounted);
    /** Nothing can be pressed while files are written. */
    void setBusy(bool isBusy);

signals:
    void saveWanted();
    void openWanted();
    /** All questions are answered; `report` as in the schema. */
    void reported(const QJsonObject &report);
    /** This line says something new, and is to be seen. */
    void said(QWidget *line);

private:
    QWidget *makeTest();
    QWidget *makeAnswers();
    /** A field with words before it, and `mm` behind it for a length. */
    QLineEdit *addField(QLayout &row, const QString &text, const QString &name, bool isLength = true);
    QButtonGroup *pair(QLayout &row, const QString &name, const QString &yes, const QString &no, const QString &spoken);
    void refresh();
    void clear();

    bool m_isBusy = false, m_isWaiting = false;
    QLabel *m_how, *m_state, *m_saved, *m_older, *m_problem, *m_outcome, *m_hint;
    QPushButton *m_save, *m_open, *m_check;
    std::array<QButtonGroup *, 3> m_ways = {}; ///< X, Y and Z.
    QButtonGroup *m_round = nullptr;
    QCheckBox *m_tooFar = nullptr;
    QLineEdit *m_number = nullptr, *m_width = nullptr, *m_depth = nullptr, *m_height = nullptr;
};
