#include "import_reader.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QIODevice>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLatin1StringView>
#include <QProcess>
#include <QStringList>
#include <QTemporaryDir>

#include <algorithm>
#include <array>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <utility>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace {

/** The first line of an answer. */
const QByteArray READ_WELL = "ok\n", READ_BADLY = "bad\n";
/** The first word of a line that says how far it is. */
const QByteArray PROGRESS = "progress ";
constexpr int LOOK_EVERY = 50;   ///< Milliseconds between two looks at whether to stop.
constexpr int TELL_EVERY = 40;   ///< Milliseconds at least between two lines of progress.
constexpr int START_WITHIN = 30000;
constexpr int CRASHED = 70;

struct Texts {
    Q_DECLARE_TR_FUNCTIONS(ImportReader)
};

/** Ends the process at once, so that the system neither asks nor writes a report about a file that is damaged. */
void endQuietly(int) { std::_Exit(CRASHED); }

void crashQuietly() {
#ifdef Q_OS_WIN
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    for (const int kind : {SIGSEGV, SIGABRT, SIGFPE, SIGILL})
        std::signal(kind, endQuietly);
#else
    // With a stack of its own, for a file that makes the kernel call itself until the stack is full.
    static std::array<char, 65536> room;
    stack_t stack{};
    stack.ss_sp = room.data();
    stack.ss_size = room.size();
    sigaltstack(&stack, nullptr);
    struct sigaction action {};
    action.sa_handler = endQuietly;
    action.sa_flags = SA_ONSTACK;
    sigemptyset(&action.sa_mask);
    for (const int kind : {SIGSEGV, SIGBUS, SIGABRT, SIGFPE, SIGILL})
        sigaction(kind, &action, nullptr);
#endif
}

/** What the process that reads tells about how far it is. */
struct Teller {
    QElapsedTimer clock;
    bool hasTold = false;
};

int tell(void *user, double done) {
    auto &teller = *static_cast<Teller *>(user);
    if (teller.hasTold && teller.clock.elapsed() < TELL_EVERY)
        return 0;
    teller.hasTold = true;
    teller.clock.start();
    const auto line = PROGRESS + QByteArray::number(done, 'f', 4) + '\n';
    const bool isHeard = std::fwrite(line.constData(), 1, std::size_t(line.size()), stdout) == std::size_t(line.size()) && std::fflush(stdout) == 0;
    return isHeard ? 0 : 1; // the app is gone
}

using Import = std::unique_ptr<hc_import, decltype(&hc_free_import)>;

ImportReport reportOf(const QJsonObject &json) {
    ImportReport report;
    report.file = json[QLatin1String("file")].toString();
    const auto format = json[QLatin1String("format")].toString();
    report.format = format == QLatin1String("stl")   ? ImportReport::Format::Stl
                    : format == QLatin1String("obj") ? ImportReport::Format::Obj
                    : format == QLatin1String("3mf") ? ImportReport::Format::ThreeMf
                                                     : ImportReport::Format::Step;
    report.parts = json[QLatin1String("parts")].toInteger();
    report.bodies = json[QLatin1String("bodies")].toInteger();
    report.surfaces = json[QLatin1String("surfaces")].toInteger();
    const auto size = json[QLatin1String("size")].toObject();
    report.x = size[QLatin1String("x")].toDouble();
    report.y = size[QLatin1String("y")].toDouble();
    report.z = size[QLatin1String("z")].toDouble();
    report.unit = json[QLatin1String("unit")].toDouble();
    report.faces = json[QLatin1String("faces")].toInteger();
    report.failed = json[QLatin1String("failed")].toInteger();
    report.triangles = json[QLatin1String("triangles")].toInteger();
    return report;
}

ImportRead refused(const QString &problem) { return {.import = nullptr, .report = {}, .mesh = nullptr, .problem = problem}; }

/** What the other process gave back: the packed file, or why there is none; neither when it was stopped. */
struct Answer {
    QByteArray packed;
    QString problem;
};

/** The answer that the other process wrote. */
Answer answerIn(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {.packed = {}, .problem = Texts::tr("Its text is damaged.")};
    const auto answer = file.readAll();
    if (answer.startsWith(READ_BADLY))
        return {.packed = {}, .problem = QString::fromUtf8(answer.sliced(READ_BADLY.size()))};
    if (!answer.startsWith(READ_WELL))
        return {.packed = {}, .problem = Texts::tr("Its text is damaged.")};
    return {.packed = answer.sliced(READ_WELL.size()), .problem = {}}; // it ends with a zero byte that is not counted, as the core needs it
}

/** Has a process of its own read the file; `more` is what it gets to know beside the path, each after a zero byte. */
Answer askProcess(const QString &path, const QByteArray &more, const QString &program, const ImportProgress &progress) {
    const QTemporaryDir folder;
    if (!folder.isValid())
        return {.packed = {}, .problem = Texts::tr("There is no room for temporary files.")};
    const auto answer = folder.filePath(QStringLiteral("answer"));
    QProcess reader;
    reader.setWorkingDirectory(folder.path());
    reader.setStandardErrorFile(QProcess::nullDevice());
    reader.start(program, {QLatin1StringView(IMPORT_ARGUMENT)});
    if (!reader.waitForStarted(START_WITHIN))
        return {.packed = {}, .problem = Texts::tr("HackCAD could not start reading it.")};
    reader.write(QFileInfo(path).absoluteFilePath().toUtf8() + '\0' + answer.toUtf8() + more);
    reader.closeWriteChannel();
    double done = 0;
    while (reader.state() != QProcess::NotRunning) {
        reader.waitForReadyRead(LOOK_EVERY);
        while (reader.canReadLine())
            if (const auto line = reader.readLine().trimmed(); line.startsWith(PROGRESS))
                done = std::clamp(line.sliced(PROGRESS.size()).toDouble(), 0.0, 1.0);
        if (progress && progress(done)) {
            reader.kill();
            reader.waitForFinished();
            return {};
        }
    }
    if (reader.exitStatus() != QProcess::NormalExit || reader.exitCode() != EXIT_SUCCESS)
        return {.packed = {}, .problem = Texts::tr("Its text is damaged.")};
    return answerIn(answer);
}

} // namespace

int serveImport() {
    crashQuietly();
    QFile asked;
    if (!asked.open(stdin, QIODevice::ReadOnly))
        return EXIT_FAILURE;
    const auto paths = asked.readAll().split('\0');
    const bool isBoard = paths.size() == 3; // with the time it was saved
    if (paths.size() != 2 && !isBoard)
        return EXIT_FAILURE;
    Teller teller;
    hc_import *read = nullptr;
    const auto status = isBoard ? hc_read_board(paths[0].constData(), paths[2].constData(), &tell, &teller, &read) : hc_read_import(paths[0].constData(), &tell, &teller, &read);
    const Import owned(read, &hc_free_import);
    const char *text = nullptr;
    const bool isRead = status == HC_OK && hc_pack_import(read, &text) == HC_OK;
    const QByteArray answer = isRead ? QByteArray() : QByteArray(hc_last_error());
    QFile file(QString::fromUtf8(paths[1]));
    if (!file.open(QIODevice::WriteOnly) || file.write(isRead ? READ_WELL : READ_BADLY) < 0 || file.write(isRead ? text : answer.constData()) < 0 ||
        !file.flush())
        return EXIT_FAILURE;
    return EXIT_SUCCESS;
}

ImportRead readImport(const QString &path, const QString &program, const ImportProgress &progress) {
    const auto answer = askProcess(path, {}, program, progress);
    if (answer.packed.isEmpty())
        return refused(answer.problem);
    hc_import *opened = nullptr;
    if (hc_open_import(answer.packed.constData(), &opened) != HC_OK)
        return refused(Texts::tr("Its text is damaged."));
    return importOf(std::shared_ptr<hc_import>(opened, &hc_free_import));
}

// trace: A-XCH-1.K6, R-ELEC-020.C1
BoardRead readBoard(const QString &path, const QString &program, const ImportProgress &progress) {
    const auto saved = QFileInfo(path).lastModified().toLocalTime().toString(QStringLiteral("yyyy-MM-ddTHH:mm:ss"));
    const auto answer = askProcess(path, '\0' + saved.toUtf8(), program, progress);
    BoardRead read{.file = QJsonDocument::fromJson(answer.packed).object(), .problem = answer.problem};
    if (read.file.isEmpty() && read.problem.isEmpty() && !answer.packed.isEmpty())
        read.problem = Texts::tr("Its text is damaged.");
    return read;
}

ImportRead importOf(const std::shared_ptr<hc_import> &import) {
    const char *report = nullptr;
    if (hc_report_import(import.get(), &report) != HC_OK)
        return refused(QString::fromUtf8(hc_last_error()));
    ImportRead read{.import = import, .report = reportOf(QJsonDocument::fromJson(report).object()), .mesh = nullptr, .problem = {}};
    const hc_mesh *mesh = nullptr;
    if (hc_import_mesh(import.get(), 1, &mesh) == HC_OK) {
        const std::unique_ptr<const hc_mesh, decltype(&hc_free_mesh)> owned(mesh, &hc_free_mesh);
        read.mesh = std::make_shared<render::Body>(*owned);
    }
    return read;
}
