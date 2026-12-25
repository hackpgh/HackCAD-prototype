// What the tests of the app do in its dialogs and questions.
#pragma once

#include <QAbstractButton>
#include <QApplication>
#include <QByteArray>
#include <QDialog>
#include <QMessageBox>
#include <QObject>
#include <QPointer>
#include <QPushButton>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QWidget>
#include <QtTest>

#include <functional>
#include <type_traits>
#include <utility>

// Does something in the dialog that the next lines of the test open, and closes it when that did not. It waits until the dialog has
// the keys: a key that a test sends to a field before that still meets the shortcuts of the window behind, where Enter ends the
// sketch. (What the app does with a real key then is in viewport_names_test.) It fails when no dialog came, and what one case leaves
// over does nothing in the next.
template <typename Dialog = QDialog>
void inTheDialog(const std::type_identity_t<std::function<void(Dialog &)>> &act, int tries = 200,
                 const QByteArray &test = QTest::currentTestFunction()) {
    QTimer::singleShot(10, qApp, [act, tries, test] {
        if (test != QTest::currentTestFunction())
            return QTest::qFail("The case before has asked for a dialog that never came: " + test, __FILE__, __LINE__);
        const QPointer<Dialog> dialog = qobject_cast<Dialog *>(QApplication::activeModalWidget());
        if (!(dialog && dialog->isActiveWindow()) && tries > 0)
            return inTheDialog<Dialog>(act, tries - 1, test);
        QVERIFY(dialog);
        if (dialog->isActiveWindow())
            act(*dialog);
        else
            QTest::qFail("The dialog never got the keys", __FILE__, __LINE__);
        if (dialog && dialog->isVisible()) {
            QTest::qFail("The dialog is still there", __FILE__, __LINE__);
            dialog->reject();
        }
    });
}

// Does `open`, and something in the dialog of that type which it opens, at once; closes the dialog when that did not. Returns
// whether one came, for a case in which none may come: a case that needs one asks QVERIFY(dialogCame(…)). Nothing is left over.
template <typename Dialog = QDialog>
bool dialogCame(const std::function<void()> &open, const std::type_identity_t<std::function<void(Dialog &)>> &act) {
    bool came = false;
    const QObject during; // takes the wish along when no dialog came
    QTimer::singleShot(0, &during, [&] {
        if (const QPointer<Dialog> dialog = qobject_cast<Dialog *>(QApplication::activeModalWidget())) {
            came = true;
            act(*dialog);
            if (dialog && dialog->isVisible())
                dialog->reject();
        }
    });
    open();
    QCoreApplication::processEvents();
    return came;
}

// A part of a dialog that a test cannot do without, by its name.
template <typename Widget = QWidget> Widget &in(const QWidget &dialog, const QString &name) {
    auto *found = dialog.findChild<Widget *>(name);
    if (!found)
        qFatal("There is no %s", qPrintable(name));
    return *found;
}

// Presses a button of the open dialog, which must be in front of everything else.
inline void pressInDialog(const QString &button) {
    auto *dialog = QApplication::activeModalWidget();
    QVERIFY(dialog);
    auto *found = dialog->findChild<QPushButton *>(button);
    QVERIFY(found);
    QVERIFY(found->isVisible());
    QTest::mouseClick(found, Qt::LeftButton);
}

// Answers the questions that appear while it lives, one after the other, by the texts of the buttons to press, and keeps what they
// said. A question that no answer is left for is cancelled, so that a test fails and does not hang.
class Answers : public QObject {
public:
    explicit Answers(QStringList buttons) : m_buttons(std::move(buttons)) {
        connect(&m_timer, &QTimer::timeout, this, [this] { answer(); });
        m_timer.start(5);
    }

    // The names of the questions that came.
    QStringList asked;
    // What they said: the text, and then the smaller one.
    QStringList said;
    // The buttons of the last one.
    QStringList offered;
    // Whether all answers were needed.
    bool allUsed() const { return m_buttons.isEmpty(); }

private:
    void answer() {
        auto *question = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
        if (!question || !question->isVisible())
            return;
        asked << question->objectName();
        said << question->text() << question->informativeText();
        offered.clear();
        const auto wanted = m_buttons.isEmpty() ? QString() : m_buttons.takeFirst();
        QAbstractButton *press = nullptr;
        for (auto *button : question->buttons()) {
            const auto text = button->text().remove(QLatin1Char('&'));
            offered << text;
            if (text == wanted)
                press = button;
        }
        if (press)
            press->click();
        else
            question->reject();
    }

    QStringList m_buttons;
    QTimer m_timer;
};
