/**
 * @file
 * What a tutorial script may do (A-TEST-1): act on named controls with the mouse and keys, as a member would, wait for the
 * model, and read results through `hc_query` (R-APP-906 C2, C3, C7). Scripts get nothing else: the window and the project
 * stay private to the harness, and tests/buildsystem/test_acceptance_scripts.py keeps the scripts to this header.
 */
#pragma once

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QStringList>

#include <Qt>

class Project;
class QWidget;
class StartWindow;

/**
 * Drives one window for one step. Each function gives false when it failed, and failure() then says why, naming the step,
 * the control or value and what was expected and found (R-APP-906 C5). Scripts chain them with `&&`.
 */
class Driver {
public:
    /** How long a wait lasts before the step fails (R-APP-906 C8). */
    static constexpr int defaultLimit = 30000;

    /**
     * @param label what failures start with, such as "S7 step 1"
     * @param limit milliseconds; less only in the harness's own tests
     */
    Driver(StartWindow &window, const Project &project, const QString &label, int limit = defaultLimit);
    ~Driver();
    Driver(const Driver &) = delete;
    Driver &operator=(const Driver &) = delete;

    /** Clicks the middle of a control with the left button. */
    bool click(const QString &control);
    /** Clicks into a field, selects what is in it and types the text, key by key. */
    bool type(const QString &control, const QString &text);
    /** Presses a key on a control. */
    bool press(const QString &control, Qt::Key key, Qt::KeyboardModifiers modifiers = Qt::NoModifier);
    /** Opens the menu of a control by clicking it, and clicks the item with that object name in it. */
    bool choose(const QString &control, const QString &item);

    /** Waits for the event that ends a rebuild, which the last action led to (R-APP-906 C3). */
    bool waitForRebuild();

    /** Checks what the window shows: "Start screen", or "<tab> workspace" such as "Model workspace". */
    bool expectShown(const QString &page);
    /** Checks the choices of a control that can be seen, in their order: the tabs of a tab bar, or the buttons in it. */
    bool expectChoices(const QString &control, const QStringList &choices);
    /**
     * Checks one member of a view of `hc_query`, as compact JSON.
     * @param view such as `project` or `outline`
     * @param member such as `name`
     * @param json such as `"bit-bins"` (with the quotes) or `[]`
     */
    bool expect(const QString &view, const QString &member, const QByteArray &json);

    /** Why the step failed; empty while it has not. */
    const QString &failure() const { return m_failure; }

private:
    QWidget *control(const QString &name);
    bool fail(const QString &what, const QString &expected, const QString &actual);
    bool fail(const QString &message);
    void act();
    void settle() const;
    QString shown() const;

    StartWindow &m_window;
    const Project &m_project; ///< Only for its read-only query().
    QString m_label;
    int m_limit;
    QString m_last;      ///< The control acted on last.
    int m_rebuilds = 0;  ///< Rebuilds since the driver was made.
    int m_waitedFor = 0; ///< Those that the last action could not have led to, or a wait has seen.
    QString m_failure;
    bool m_isRebuilding = false;
    QMetaObject::Connection m_counting, m_watching;
};
