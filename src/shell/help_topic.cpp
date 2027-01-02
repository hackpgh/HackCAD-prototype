#include "help_topic.h"

#include "interface_scale.h"
#include "scroll_dialog.h"
#include "wrapped_label.h"

#include <QCoreApplication>
#include <QDialog>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>

using namespace Qt::StringLiterals;

namespace {

/** The topic, a paragraph each. Sources, read on 2027-01-01: the help pages of Prusa Research on belt tension of the MK3 (the low note and
 *  the pinch) and of the Voron project on secondary printer tuning (plucking, and the wear of a belt that is too tight). */
constexpr const char *PARAGRAPHS[] = {
    QT_TRANSLATE_NOOP("HelpTopic", "A belt that is too loose lets the carriage lag behind the motor. You can hear whether it is tight enough."),
    QT_TRANSLATE_NOOP("HelpTopic", "1. Slide the idler along its slot until the belt has no slack, and tighten its bolts."),
    QT_TRANSLATE_NOOP("HelpTopic", "2. Pluck the longest free piece of the belt, as you would a guitar string."),
    QT_TRANSLATE_NOOP("HelpTopic", "3. Listen: a belt that is tight enough sounds like a low bass string. One that only flaps is too loose."),
    QT_TRANSLATE_NOOP("HelpTopic", "4. Pinch the two sides of the belt together with two fingers. It should be possible, with a little resistance."),
    QT_TRANSLATE_NOOP("HelpTopic", "5. Loosen the bolts, move the idler and try again until both are right. Then move the carriage by hand from end to end: it should run smoothly."),
    QT_TRANSLATE_NOOP("HelpTopic", "Do not go for a high note: a belt that is too tight wears faster and pulls on the motor and its pulley."),
    QT_TRANSLATE_NOOP("HelpTopic", "The right note depends on the belt and on the length of its free piece, so no number fits all. Where the maker of your machine gives one, go by that."),
};

} // namespace

// trace: R-APP-023.C2, R-APP-023.C4
void showTwangTest(QWidget &window) {
    if (auto *open = window.findChild<QDialog *>(u"helpTopic"_s); open && open->isVisible()) {
        open->raise();
        return open->activateWindow();
    }
    auto *dialog = new QDialog(&window);
    dialog->setObjectName(u"helpTopic"_s);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(QCoreApplication::translate("HelpTopic", "Twang test"));
    auto *content = new QWidget;
    auto *rows = new QVBoxLayout(content);
    setScaledMargins(*rows, 0);
    setScaledSpacing(*rows, 10);
    for (const auto *paragraph : PARAGRAPHS) {
        auto *text = new WrappedLabel;
        text->showText(QCoreApplication::translate("HelpTopic", paragraph));
        text->setTextInteractionFlags(Qt::TextSelectableByMouse);
        rows->addWidget(text);
    }
    rows->addStretch();
    auto *close = new QPushButton(QCoreApplication::translate("HelpTopic", "Close"));
    close->setObjectName(u"helpTopicClose"_s);
    close->setDefault(true);
    QObject::connect(close, &QPushButton::clicked, dialog, &QDialog::accept);
    auto *buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(close);
    auto *scroll = scroll_dialog::fill(*dialog, content, buttons);
    scroll_dialog::fit(*dialog, [=] { return scroll_dialog::wantedSize(*dialog, *content, *scroll, *close, 420, 640); });
    dialog->show(); // beside the work: the member reads it at the machine
}
