// Answers the questions of the app in tests.
#pragma once

#include <QAbstractButton>
#include <QApplication>
#include <QMessageBox>
#include <QStringList>
#include <QTimer>

#include <utility>

// Answers the questions that appear while it lives, one after the other, and keeps what they said. A question that no answer is
// left for is cancelled, so that a test fails and does not hang.
class Answers : public QObject {
    Q_OBJECT
public:
    // The texts of the buttons to press.
    explicit Answers(QStringList buttons) : m_buttons(std::move(buttons)) {
        connect(&m_timer, &QTimer::timeout, this, &Answers::answer);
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
