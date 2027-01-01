#include "linked_boards.h"

#include "project.h"
#include "sketch_command.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>

#include <algorithm>
#include <functional>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr int SETTLED = 500;             ///< In ms: a file that has not changed for so long is taken as written.
constexpr int HELD = 200;                ///< In ms, between two looks at whether the open tool is done.
constexpr qint64 PIECE = 1 << 20;        ///< In bytes, between two looks at whether to stop.
constexpr qint64 MOST = qint64(1) << 30; ///< In bytes: a larger file is no board, which the reader says.

/** The computer of a path such as `//server/share/board.kicad_pcb`; empty for one on this computer. */
QString computerOf(const QString &path) {
    const auto plain = QString(path).replace(u'\\', u'/');
    if (plain.startsWith("//"_L1))
        return plain.section(u'/', 2, 2).toLower();
    return plain.startsWith("/net/"_L1) ? plain.section(u'/', 2, 2).toLower() : QString();
}

/** The folder of a file, or the nearest one above it that is there. */
QString folderToWatch(const QString &path) {
    QDir folder = QFileInfo(path).absoluteDir();
    while (!folder.exists() && !folder.isRoot()) {
        const auto above = QFileInfo(folder.absolutePath()).absolutePath();
        if (above == folder.absolutePath())
            break;
        folder.setPath(above);
    }
    return folder.absolutePath();
}

LinkedBoard boardOf(const QJsonObject &one) {
    LinkedBoard board;
    board.layout = one[u"layout"].toString();
    board.part = one[u"part"].toString();
    board.name = one[u"name"].toString();
    board.file = one[u"file"].toString();
    board.path = one[u"path"].toString();
    board.hash = one[u"hash"].toString();
    board.saved = one[u"saved"].toString();
    board.changes = one[u"changes"].toArray();
    return board;
}

} // namespace

bool isAway(const QString &path, const QString &project) {
    const auto computer = computerOf(path);
    return !computer.isEmpty() && computer != computerOf(project);
}

LinkedBoards::LinkedBoards(Project &project, std::function<bool()> isHeld, QObject *parent)
    : QObject(parent), m_project(project), m_isHeld(std::move(isHeld)),
      m_read([program = QCoreApplication::applicationFilePath()](const QString &path, const ImportProgress &progress) { return readBoard(path, program, progress); }),
      m_link([](const Ask &ask, const JobToken &token) { return ask.read(ask.path, [&token](double) { return token.isCancelled(); }); },
             [this](const Ask &ask) { return ask.project == m_number && !m_project.isClosed(); },
             [this](const Ask &, const BoardRead &read) {
                 if (read.file.isEmpty()) {
                     emit refused(read.problem);
                     return;
                 }
                 QSet<QString> before;
                 for (const auto &one : std::as_const(m_boards))
                     before.insert(one.layout);
                 if (!m_project.execute(commandText(u"link_board"_s, {{u"file"_s, read.file}}, newId()))) {
                     emit refused(m_project.problem());
                     return;
                 }
                 follow(false);
                 const auto made = std::ranges::find_if(m_boards, [&before](const auto &one) { return !before.contains(one.layout); });
                 if (made != m_boards.end())
                     emit linked(QString(made->layout));
             }),
      m_look(&LinkedBoards::look,
             [this](const Look &look) { return look.project == m_number && !m_project.isClosed(); },
             [this](const Look &look, const Seen &seen) {
                 take(look, seen);
                 next();
             }) {
    m_settle.setSingleShot(true);
    m_settle.setInterval(SETTLED);
    connect(&m_settle, &QTimer::timeout, this, [this] {
        for (const auto &due : std::exchange(m_due, {}))
            expect(due);
    });
    m_wait.setSingleShot(true);
    m_wait.setInterval(HELD);
    connect(&m_wait, &QTimer::timeout, this, &LinkedBoards::applyWaiting);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this](const QString &path) {
        for (const auto &one : std::as_const(m_boards))
            if (one.path == path)
                m_due.append({.layout = one.layout, .path = path, .isAsked = false, .isSure = true});
        m_settle.start();
        watch(); // a file that was replaced is no longer watched
    });
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this](const QString &folder) {
        for (const auto &one : std::as_const(m_boards))
            if (!m_followed[one.layout].isAway && folderToWatch(one.path) == folder)
                m_due.append({.layout = one.layout, .path = one.path, .isAsked = false, .isSure = false});
        if (!m_settle.isActive()) // a folder in which something happens all the time puts nothing off
            m_settle.start();
        watch();
    });
    connect(&project, &Project::opened, this, &LinkedBoards::begin);
    connect(&project, &Project::changed, this, [this] { follow(false); });
    begin();
}

LinkedBoard *LinkedBoards::at(const QString &layout) {
    const auto found = std::ranges::find(m_boards, layout, &LinkedBoard::layout);
    return found == m_boards.end() ? nullptr : &*found;
}

const LinkedBoard *LinkedBoards::find(const QString &layout) const {
    const auto found = std::ranges::find(m_boards, layout, &LinkedBoard::layout);
    return found == m_boards.end() ? nullptr : &*found;
}

bool LinkedBoards::isBusy() const { return m_settle.isActive() || !m_queue.isEmpty() || !m_waiting.isEmpty() || m_look.isRunning() || m_link.isRunning(); }

/** Another project is open: everything of the last one is forgotten. */
void LinkedBoards::begin() {
    ++m_number;
    m_link.cancel();
    m_look.cancel();
    m_settle.stop();
    m_wait.stop();
    m_due.clear();
    m_queue.clear();
    m_waiting.clear();
    m_followed.clear();
    m_boards.clear();
    follow(true);
}

/** Reads which boards the project has now, and looks at the files of those that came. */
// trace: R-ELEC-021.C1
void LinkedBoards::follow(bool isOpened) {
    QList<LinkedBoard> boards;
    const auto text = m_project.isClosed() ? std::nullopt : m_project.query(u"linked_boards"_s, "{}");
    const auto listed = QJsonDocument::fromJson(text.value_or("{}")).object()[u"boards"].toArray();
    QList<Due> fresh;
    for (const auto &one : listed) {
        auto board = boardOf(one.toObject());
        const auto *known = find(board.layout);
        if (known) {
            board.state = known->state;
            board.notice = known->notice;
        }
        if (!m_followed.contains(board.layout)) { // one that Undo brings back is known, so that nothing is read again for it
            auto &file = m_followed[board.layout];
            file.isAway = isOpened && isAway(board.path, m_project.path());
            if (!isOpened)
                file.seen = board.hash; // it was read just now
        }
        if ((!known || known->path != board.path) && !m_followed[board.layout].isAway)
            fresh.append({.layout = board.layout, .path = board.path, .isAsked = false, .isSure = true});
        boards.append(board);
    }
    const bool isOther = !fresh.isEmpty() || boards.size() != m_boards.size();
    m_boards = std::move(boards);
    m_waiting.removeIf([this](const auto &one) { return !find(one.key()); });
    for (const auto &due : std::as_const(fresh))
        expect(due);
    if (isOther)
        watch();
    tell();
}

/** Watches each file and its folder, where a file that was replaced or is gone comes back. */
void LinkedBoards::watch() {
    QSet<QString> wanted;
    for (const auto &one : std::as_const(m_boards)) {
        if (m_followed[one.layout].isAway)
            continue;
        wanted.insert(folderToWatch(one.path));
        if (QFileInfo(one.path).isFile())
            wanted.insert(one.path);
    }
    const auto now = m_watcher.files() + m_watcher.directories();
    QStringList over;
    for (const auto &path : now)
        if (!wanted.remove(path))
            over << path;
    if (!over.isEmpty())
        m_watcher.removePaths(over);
    if (!wanted.isEmpty())
        m_watcher.addPaths(wanted.values());
}

/** Looks at a file as soon as no other one is looked at. */
void LinkedBoards::expect(const Due &due) {
    const auto same = std::ranges::find(m_queue, due.layout, &Due::layout);
    if (same == m_queue.end()) {
        m_queue.append(due);
    } else if (due.isAsked || !same->isAsked) {
        const bool isSure = same->isSure || due.isSure;
        *same = due;
        same->isSure = isSure;
    }
    if (const auto *running = m_look.input(); running && running->layout == due.layout && (due.isAsked || (due.isSure && !running->isAsked)))
        m_look.cancel(); // it reads what is old by now
    next();
}

void LinkedBoards::next() {
    while (!m_look.isRunning() && !m_queue.isEmpty()) {
        const auto due = m_queue.takeFirst();
        const auto *board = find(due.layout);
        if (!board)
            continue;
        auto &file = m_followed[due.layout];
        m_waiting.remove(due.layout);
        m_look.start({.project = m_number,
                      .layout = due.layout,
                      .path = due.path,
                      .known = board->hash,
                      .seen = file.seen,
                      .stamp = due.isSure ? Stamp{} : file.stamp,
                      .isAsked = due.isAsked,
                      .read = m_read});
    }
}

/** Beside the window: whether the file has something new, and what. */
// trace: R-ELEC-021.C2
LinkedBoards::Seen LinkedBoards::look(const Look &look, const JobToken &token) {
    Seen seen;
    const QFileInfo info(look.path);
    if (!info.isFile()) { // a pipe or a device would never end
        seen.isMissing = true;
        return seen;
    }
    seen.stamp = {.time = info.lastModified().toMSecsSinceEpoch(), .size = info.size()};
    seen.hash = look.seen;
    if (!look.isAsked && seen.stamp == look.stamp) {
        seen.isSame = true;
        return seen;
    }
    QFile file(look.path);
    if (file.open(QIODevice::ReadOnly) && seen.stamp.size <= MOST) {
        QCryptographicHash hash(QCryptographicHash::Sha256);
        for (auto piece = file.read(PIECE); !piece.isEmpty() && !token.isCancelled(); piece = file.read(PIECE))
            hash.addData(piece);
        seen.hash = QString::fromLatin1(hash.result().toHex());
    } else {
        seen.hash = u"%1-%2"_s.arg(seen.stamp.time).arg(seen.stamp.size); // the reader says what is wrong with it
    }
    if (!look.isAsked && (seen.hash == look.seen || seen.hash == look.known)) {
        seen.isSame = true; // as it is in the project, or as it was when a reload was undone or it could not be read
        return seen;
    }
    if (!token.isCancelled())
        seen.board = look.read(look.path, [&token](double) { return token.isCancelled(); });
    return seen;
}

// trace: R-ELEC-021.C7
void LinkedBoards::take(const Look &look, const Seen &seen) {
    const auto *board = find(look.layout);
    if (!board || (!look.isAsked && board->path != look.path))
        return;
    auto &file = m_followed[look.layout];
    if (seen.isMissing || seen.isSame || seen.board.file.isEmpty()) {
        file.isAsked = false;
        file.isAway = false;
        file.isMissing = seen.isMissing;
        if (!seen.isMissing) {
            file.stamp = seen.stamp;
            if (seen.hash == board->hash)
                file.problem.clear();
            else if (!seen.isSame)
                file.problem = seen.board.problem;
            file.seen = seen.hash;
        }
        watch();
        tell();
        return;
    }
    if (m_isHeld()) {
        m_waiting.insert(look.layout, {look, seen});
        m_wait.start();
        return;
    }
    apply(look, seen);
}

void LinkedBoards::applyWaiting() {
    if (m_isHeld()) {
        m_wait.start();
        return;
    }
    for (const auto &[look, seen] : std::exchange(m_waiting, {}))
        take(look, seen);
}

/** Puts what was read in the place of the board, as one step. */
// trace: R-ELEC-021.C4
void LinkedBoards::apply(const Look &look, const Seen &seen) {
    const auto hash = seen.board.file[u"board"][u"hash"].toString();
    const auto before = find(look.layout)->hash;
    m_followed[look.layout] = {.seen = hash, .stamp = seen.stamp, .problem = {}, .isMissing = false, .isAway = false, .isAsked = false};
    const bool isNew = m_project.execute(commandText(u"reload_board"_s, {{u"layout"_s, look.layout}, {u"file"_s, seen.board.file}}, newId()));
    const auto problem = isNew ? QString() : m_project.problem();
    follow(false);
    if (auto *board = at(look.layout); board && isNew && hash != before)
        board->notice = LinkedBoard::Notice::Reloaded;
    if (!isNew && !problem.startsWith("unchanged"_L1))
        m_followed[look.layout].problem = problem;
    watch();
    tell();
}

/** Works out how each file stands, and what there is to say of it. */
// trace: SCR-ELEC-04.S1, S2, S3, A1
void LinkedBoards::tell() {
    using Notice = LinkedBoard::Notice;
    for (auto &board : m_boards) {
        const auto &file = std::as_const(m_followed).value(board.layout);
        const auto was = board.state;
        board.problem = file.problem;
        board.state = file.isAway                ? LinkState::Away
                      : file.isAsked             ? LinkState::Reading
                      : file.isMissing           ? LinkState::Missing
                      : !board.problem.isEmpty() ? LinkState::Unreadable
                      : file.seen.isEmpty()      ? LinkState::Reading
                      : file.seen == board.hash  ? LinkState::UpToDate
                                                 : LinkState::Newer;
        const auto due = board.state == LinkState::Away ? Notice::Away : board.state == LinkState::Missing ? Notice::Missing : board.state == LinkState::Unreadable ? Notice::Unreadable : Notice::None;
        if (due != Notice::None) {
            if (was != board.state || (board.notice != Notice::None && board.notice != due))
                board.notice = due;
        } else if (board.notice != Notice::Reloaded || board.state == LinkState::Newer) {
            board.notice = Notice::None;
        }
    }
    emit changed();
}

void LinkedBoards::link(const QString &path) { m_link.start({.project = m_number, .path = path, .read = m_read}); }

void LinkedBoards::reload(const QString &layout, const QString &path) {
    const auto *board = find(layout);
    if (!board)
        return;
    const Due due{.layout = layout, .path = path.isEmpty() ? board->path : path, .isAsked = true, .isSure = true};
    m_followed[layout].isAsked = true;
    expect(due);
    tell();
}

void LinkedBoards::dismiss(const QString &layout) {
    if (auto *board = at(layout))
        board->notice = LinkedBoard::Notice::None;
    emit changed();
}
