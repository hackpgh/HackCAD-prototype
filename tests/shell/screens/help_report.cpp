// The dialog to report a problem (DLG-HELP-01), with a draft and a token.
#include "screen_states.h"

#include "fake_reports.h"
#include "report_dialog.h"
#include "settings.h"
#include "tester_reports.h"

#include <memory>

namespace {

using Qt::StringLiterals::operator""_s;

void openState(Opened &opened, const QString &) {
    opened.store = std::make_unique<FakeStore>();
    opened.store->saved = u"ghp_EXAMPLE"_s;
    opened.sink = std::make_unique<RecordingSink>();
    opened.reports = std::make_unique<TesterReports>(*opened.settings, *opened.store, *opened.sink);
    opened.reports->setDetails([] { // those of the mockup
        return report::Details{"0.1.0", "214", "Windows 11, x86_64", "Intel(R) UHD Graphics", "31.0.101", "Model"};
    });
    opened.reports->setDraft(u"Fillet fails on the lip of the phone stand"_s,
                             u"I picked the short edge at the front of the lip and typed 2 mm.\nI expected a round edge. "
                             "The fillet turned red and the edge stayed sharp."_s);
    opened.window = std::make_unique<ReportDialog>(*opened.reports);
}

const ScreenRegistration reg([] {
    ScreenSetup screen;
    screen.id = u"DLG-HELP-01"_s;
    screen.open = openState;
    return screen;
}());

} // namespace
