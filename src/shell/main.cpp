/**
 * @file
 * Starts the desktop app.
 */
#include "credential_store.h"
#include "file_open.h"
#include "github_sink.h"
#include "import_reader.h"
#include "self_measure.h"
#include "project.h"
#include "restore_dialog.h"
#include "settings.h"
#include "start_window.h"
#include "tester_reports.h"
#include "theme.h"
#include "translations.h"
#include "update_check.h"

#include "hackcad/hc_api.h"

#include <QApplication>
#include <QStandardPaths>

#include <cstdio>
#include <string_view>

int main(int argc, char *argv[]) {
    if (argc == 2 && std::string_view(argv[1]) == IMPORT_ARGUMENT)
        return serveImport(); // the app started itself to read a file, and shows nothing
    if (argc == 2 && std::string_view(argv[1]) == "--version") { // R-APP-910 C5: the version of the tag, no window
        std::fputs("HackCAD " HACKCAD_VERSION "\n", stdout);
        return 0;
    }
    if (const auto measured = self_measure::run(argc, argv)) // R-APP-911 C2, R-APP-912 TC-M1: no window of the member's
        return *measured;
    QApplication::setAttribute(Qt::AA_DontCreateNativeWidgetSiblings); // only the 3D view has a window of its own
    QApplication app(argc, argv);
    QApplication::setApplicationName(QString::fromUtf8(hc_app_name())); // also names the folder for its data
    QApplication::setApplicationVersion(QStringLiteral(HACKCAD_VERSION));
    Project project(Project::Recovery{QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) +
                                      QStringLiteral("/recovery")});
    Settings settings(QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation) + QStringLiteral("/settings.ini"));
    followAppearance(settings);
    useLanguage(settings.language(), translationFolders(settings.memberFolder())); // before the first window (R-APP-027 C4)
    // Problem reports of testers: the token in the system's store, the reports to GitHub, and only on the tester's click.
    GitHubSink::tlsBackend(); // the system's TLS, chosen before anything else could start another
    const auto store = CredentialStore::system();
    GitHubSink::Options github;
    github.repository = [&settings] { return settings.reportRepository(); };
    GitHubSink sink(*store, github);
    TesterReports reports(settings, *store, sink);
    StartWindow window(project, settings);
    window.useTesterReports(reports);
    // A .hackcad file double-clicked: on macOS an event, elsewhere an argument (R-APP-018 C4).
    const FileOpenRequests opened([&window](const QString &file) { window.files().open(file); });
    window.show();
    offerRecovery(project, &window);
    if (const auto file = FileOpenRequests::projectArgument(QApplication::arguments()); !file.isEmpty())
        window.files().open(file);
    // Asks for a newer version only when the member turned that on (R-APP-020 C3).
    UpdateCheck::Options latest;
    latest.version = QStringLiteral(HACKCAD_VERSION);
    UpdateCheck updates(settings, latest);
    updates.start();
    return app.exec();
}
