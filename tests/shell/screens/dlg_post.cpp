// Post G-code (DLG-CAM-03) for the top of the router table: the file of a dry run, ready to be saved (S3), what is in the way while the
// job is not simulated and nobody has said what holds the blank (S1), and the file after it was saved (S4) with the check box of E8.
#include "milled_top.h"

#include "cam_bar.h"
#include "post_desk.h"
#include "post_dialog.h"

#include <QAction>
#include <QJsonObject>
#include <QPushButton>

#include <utility>

namespace {

using namespace Qt::StringLiterals;
using milled_top::run;

const QString BLOCKED = u"blocked"_s, SAVED = u"saved"_s;

/** Held with tape that somebody checked, and simulated. */
bool prepare(Project &project, const StartWindow &window) {
    const QJsonObject tape{{u"setup"_s, u"setup-1"_s}, {u"workholding"_s, QJsonObject{{u"kind"_s, u"tape"_s}}}};
    if (!run(project, u"change_setup"_s, tape) || !run(project, u"change_setup"_s, {{u"setup"_s, u"setup-1"_s}, {u"confirmGrip"_s, true}}) || !milled_top::isStill(project, window))
        return false;
    window.findChild<CamBar *>()->findChild<QAction *>(u"cam-simulate"_s)->trigger();
    return milled_top::isSimulated(project, window) && window.findChild<CamMode *>()->simulation().run().result().findings.isEmpty();
}

/** The dialog once the core has answered. */
PostDialog *answered(const StartWindow &window) {
    auto *dialog = window.findChild<PostDialog *>();
    return dialog && QTest::qWaitFor([dialog] { return !dialog->isBusy(); }, 120000) ? dialog : nullptr;
}

void openPost(Opened &opened, const QString &state) {
    auto window = milled_top::openWindow(opened);
    if (!window || (state != BLOCKED && !prepare(*opened.project, *window)))
        return;
    opened.popup = [&window = *window, state]() -> QWidget * {
        window.findChild<CamBar *>()->findChild<QAction *>(u"cam-post"_s)->trigger();
        auto *dialog = answered(window);
        if (dialog && state == SAVED) {
            dialog->findChild<QPushButton *>(u"DLG-CAM-03.E7"_s)->click();
            dialog = answered(window);
        }
        settleLayout();
        return dialog;
    };
    opened.window = std::move(window);
}

const ScreenRegistration registration([] {
    ScreenSetup screen;
    screen.id = u"DLG-CAM-03"_s;
    screen.needsGraphics = true; // the job is made in the window
    screen.states = QStringList{BLOCKED, SAVED};
    screen.pictureStates = screen.states;
    screen.open = openPost;
    return screen;
}());

} // namespace
