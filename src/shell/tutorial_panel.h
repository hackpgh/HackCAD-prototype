/**
 * @file
 * The panel of a tutorial beside the model (SCR-HELP-04).
 */
#pragma once

#include <QFrame>
#include <QList>
#include <QString>
#include <QStringList>

class QBoxLayout;
class QLabel;
class QProgressBar;
class QPushButton;
class QScrollArea;
class QWidget;
class WrappedLabel;

/** What the panel shows of one step. */
struct TutorialPage {
    QString name;         ///< Of the tutorial.
    int number = 1;       ///< Of the step, from 1.
    int steps = 1;        ///< How many there are.
    int done = 0;         ///< How many of them are done, from the first on.
    int minutes = 0;      ///< About how many are left.
    QString before;       ///< The step that was just done; empty for none.
    QString text, why;    ///< Of the step.
    QStringList actions;  ///< What to do now; all of it for a step that one looks back at.
    bool isBack = false;  ///< Whether it is a step before the one to do.
    bool isOff = false;   ///< Whether something beside the step was changed (S2).
    bool exports = false; ///< Whether the button Export belongs to it.

    bool operator==(const TutorialPage &) const = default;
};

/**
 * Says what to do and has the ways through a tutorial. It asks nothing and closes nothing: its owner does what the buttons say. The last
 * page names what was made and where to go from there (S3).
 */
class TutorialPanel : public QFrame {
    Q_OBJECT
public:
    explicit TutorialPanel(QWidget *parent = nullptr);

    /** Whether it lies over the view: its buttons are in one row then, and where there is little room its words can be scrolled. */
    void setFlat(bool flat);
    /** Shows a step. */
    void showStep(const TutorialPage &page);
    /** Shows the end: `made` says what was made, `others` are the names of the other tutorials by their IDs. */
    void showEnd(const QString &made, const QList<std::pair<QString, QString>> &others);
    /** What is shown now; not for the end. */
    const TutorialPage &page() const { return m_page; }
    /** Says why a step could not be done; empty takes it away. */
    void showProblem(const QString &problem);
    /** The button Export, which the tutorials point at. */
    QPushButton &exportButton() const { return *m_export; }
    /** Tells screen readers what the step is now. */
    void announce();

signals:
    void showMeWanted();
    void backWanted();
    /** Skip step, or Next while one looks back. */
    void onWanted();
    void undoWanted();
    void exportWanted();
    void leaveWanted();
    void ownWanted();
    /** Another tutorial, by its ID. */
    void anotherWanted(const QString &id);

private:
    void write();

    TutorialPage m_page;
    bool m_isFlat = false;
    QScrollArea *m_words = nullptr;
    QList<QBoxLayout *> m_rows; ///< Those that are columns beside the view and rows over it.
    QWidget *m_stepPart, *m_stepButtons, *m_endPart, *m_offPart, *m_head, *m_text;
    QLabel *m_count, *m_left;
    WrappedLabel *m_name, *m_before, *m_step, *m_why, *m_actions, *m_offText, *m_problem, *m_made;
    QProgressBar *m_progress;
    QPushButton *m_export, *m_show, *m_back, *m_on, *m_leave, *m_another;
};
