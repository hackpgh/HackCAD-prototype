#include "driver.h"

#include "project.h"
#include "start_screen.h"
#include "start_window.h"

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMenu>
#include <QTabBar>
#include <QTimer>
#include <QtTest>

#include <algorithm>

using Qt::StringLiterals::operator""_s;

namespace {

QString compact(const QJsonValue &value) {
    if (value.isUndefined())
        return u"nothing"_s;
    // QJsonDocument writes only arrays and objects, so a single value is wrapped and unwrapped.
    const auto text = QString::fromUtf8(QJsonDocument(QJsonArray{value}).toJson(QJsonDocument::Compact));
    return text.mid(1, text.size() - 2);
}

} // namespace

Driver::Driver(StartWindow &window, const Project &project, const QString &label, int limit)
    : m_window(window), m_project(project), m_label(label), m_limit(limit) {
    m_counting = QObject::connect(&project, &Project::rebuilt, &window, [this] { ++m_rebuilds; });
    m_watching = QObject::connect(&project, &Project::rebuildMoved, &window, [this, &project] { m_isRebuilding = project.rebuild().isRunning; });
    m_isRebuilding = project.rebuild().isRunning;
}

Driver::~Driver() {
    QObject::disconnect(m_counting);
    QObject::disconnect(m_watching);
}

// Lets queued connections and posted events, which a click may have started, run to their end, and then the rebuild that they led
// to, which runs on the thread of the core. One that takes too long is for waitForRebuild() to tell.
void Driver::settle() const {
    const auto passOn = [] {
        for (int round = 0; round < 3; ++round) {
            QCoreApplication::sendPostedEvents();
            QCoreApplication::processEvents(QEventLoop::AllEvents);
        }
    };
    passOn();
    if (!m_isRebuilding)
        return;
    (void)QTest::qWaitFor([this] { return !m_isRebuilding; }, m_limit);
    passOn();
}

QWidget *Driver::control(const QString &name) {
    settle(); // a control that was just added is shown by a posted event
    m_last = name;
    auto *widget = m_window.findChild<QWidget *>(name);
    if (!widget) {
        fail(u"there is no control named %1"_s.arg(name));
        return nullptr;
    }
    // A member cannot reach what is hidden or switched off, so neither can a script.
    if (!widget->isVisible()) {
        fail(name, u"shown"_s, u"hidden"_s);
        return nullptr;
    }
    if (!widget->isEnabled()) {
        fail(name, u"enabled"_s, u"disabled"_s);
        return nullptr;
    }
    return widget;
}

void Driver::act() {
    m_waitedFor = m_rebuilds; // a rebuild before this action is not one it led to
}

bool Driver::fail(const QString &what, const QString &expected, const QString &actual) {
    return fail(u"%1 — expected %2, actual %3"_s.arg(what, expected, actual));
}

bool Driver::fail(const QString &message) {
    if (m_failure.isEmpty()) // the first one is the cause
        m_failure = m_label + u": "_s + message;
    return false;
}

bool Driver::click(const QString &name) {
    auto *widget = control(name);
    if (!widget)
        return false;
    act();
    QTest::mouseClick(widget, Qt::LeftButton, Qt::NoModifier, widget->rect().center());
    settle();
    return true;
}

bool Driver::type(const QString &name, const QString &text) {
    auto *widget = control(name);
    if (!widget)
        return false;
    act();
    QTest::mouseClick(widget, Qt::LeftButton, Qt::NoModifier, widget->rect().center());
    QTest::keyClick(widget, Qt::Key_A, Qt::ControlModifier); // Command on a Mac, as Qt maps it
    QTest::keyClicks(widget, text);
    settle();
    return true;
}

bool Driver::press(const QString &name, Qt::Key key, Qt::KeyboardModifiers modifiers) {
    auto *widget = control(name);
    if (!widget)
        return false;
    act();
    QTest::keyClick(widget, key, modifiers);
    settle();
    return true;
}

bool Driver::choose(const QString &name, const QString &item) {
    auto *widget = control(name);
    if (!widget)
        return false;
    act();
    // A menu opened by a click runs until it closes, so the click into it comes from a timer.
    bool found = false, gaveUp = false;
    QElapsedTimer waited;
    waited.start();
    QTimer timer;
    timer.setInterval(10);
    QObject::connect(&timer, &QTimer::timeout, [&] {
        auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
        if (!menu) {
            if (waited.elapsed() > m_limit) {
                gaveUp = true;
                timer.stop();
            }
            return;
        }
        timer.stop();
        const auto actions = menu->actions();
        const auto at = std::find_if(actions.begin(), actions.end(), [&](const QAction *a) { return a->objectName() == item; });
        if (at == actions.end() || !(*at)->isEnabled() || !(*at)->isVisible()) {
            menu->close();
            return;
        }
        found = true;
        QTest::mouseClick(menu, Qt::LeftButton, Qt::NoModifier, menu->actionGeometry(*at).center());
    });
    timer.start();
    QTest::mouseClick(widget, Qt::LeftButton, Qt::NoModifier, widget->rect().center());
    (void)QTest::qWaitFor([&] { return !timer.isActive(); }, m_limit + 1000); // the timer says what happened
    timer.stop();
    settle();
    if (gaveUp)
        return fail(name, u"a menu"_s, u"no menu after %1 s"_s.arg(m_limit / 1000.0));
    if (!found)
        return fail(name, u"an item %1 in its menu"_s.arg(item), u"none that can be chosen"_s);
    return true;
}

bool Driver::waitForRebuild() {
    if (!m_failure.isEmpty())
        return false;
    if (m_rebuilds == m_waitedFor && !QTest::qWaitFor([this] { return m_rebuilds > m_waitedFor; }, m_limit))
        return fail(u"waited %1 s after %2 for the rebuild-finished event (Project::rebuilt), which did not come"_s.arg(
            m_limit / 1000.0).arg(m_last.isEmpty() ? u"the start"_s : m_last));
    m_waitedFor = m_rebuilds;
    return true;
}

QString Driver::shown() const {
    if (m_window.startScreen().isVisible())
        return u"Start screen"_s;
    if (const auto *tabs = m_window.findChild<QTabBar *>(u"SCR-SHELL-02.E1"_s); tabs && tabs->currentIndex() >= 0)
        return tabs->tabText(tabs->currentIndex()).remove(u'&') + u" workspace"_s;
    return u"no page"_s;
}

bool Driver::expectShown(const QString &page) {
    settle();
    const auto actual = shown();
    return actual == page || fail(m_last.isEmpty() ? u"the window"_s : m_last, page, actual);
}

bool Driver::expectChoices(const QString &name, const QStringList &choices) {
    settle();
    const auto *widget = m_window.findChild<QWidget *>(name);
    if (!widget)
        return fail(u"there is no control named %1"_s.arg(name));
    QStringList seen;
    if (const auto *bar = qobject_cast<const QTabBar *>(widget)) {
        for (int i = 0; i < bar->count(); ++i)
            if (bar->isVisible() && bar->isTabVisible(i) && !bar->tabRect(i).isEmpty())
                seen << bar->tabText(i);
    } else {
        auto buttons = widget->findChildren<QAbstractButton *>();
        buttons.removeIf([](const QAbstractButton *b) { return !b->isVisible(); });
        std::ranges::sort(buttons, {}, [&](const QAbstractButton *b) { return b->mapTo(widget, QPoint()).x(); });
        for (const auto *button : buttons)
            seen << button->text();
    }
    for (auto &text : seen)
        text.remove(u'&');
    return seen == choices || fail(name, choices.join(u", "_s), seen.isEmpty() ? u"nothing shown"_s : seen.join(u", "_s));
}

bool Driver::expect(const QString &view, const QString &member, const QByteArray &json) {
    settle();
    const auto what = view + u'.' + member;
    QString reason;
    const auto text = m_project.query(view, "{}", &reason);
    if (!text)
        return fail(what, QString::fromUtf8(json), u"no answer from hc_query: "_s + reason);
    const auto wanted = QJsonDocument::fromJson("[" + json + "]");
    if (!wanted.isArray())
        return fail(u"%1: the expected value %2 is not JSON"_s.arg(what, QString::fromUtf8(json)));
    const auto actual = QJsonDocument::fromJson(*text).object().value(member);
    return actual == wanted.array().first() || fail(what, compact(wanted.array().first()), compact(actual));
}
