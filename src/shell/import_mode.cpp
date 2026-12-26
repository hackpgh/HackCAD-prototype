#include "import_mode.h"

#include "body_processes.h"
#include "library_drag.h"
#include "model_tree.h"
#include "move_reference_dialog.h"
#include "project.h"
#include "sketch_shelf.h"
#include "project_files.h"
#include "step_edit.h"
#include "viewport.h"

#include <QAction>
#include <QDropEvent>
#include <QEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QHash>
#include <QMimeData>
#include <QSet>
#include <QTimer>
#include <QUrl>

namespace {

const QString IMPORT_ENTRY = QStringLiteral("import");

/** The endings that HackCAD reads, in small letters. */
const QStringList &endings() {
    static const QStringList all{QStringLiteral("step"), QStringLiteral("stp"), QStringLiteral("stl"), QStringLiteral("obj"),
                                 QStringLiteral("3mf")};
    return all;
}

} // namespace

ImportMode::ImportMode(const ModeHost &host)
    : m_project(host.project), m_settings(host.settings), m_viewport(host.viewport), m_tree(host.tree), m_showModel(host.showModel),
      m_ask([this] { return askFile(); }), m_action(new QAction(tr("&Import…"), this)), m_bodies(host.project, host.viewport) {
    setParent(&host.owner);
    m_action->setObjectName(QStringLiteral("fileImport"));
    m_action->setMenuRole(QAction::NoRole);
    m_action->setEnabled(!m_project.isClosed());
    connect(m_action, &QAction::triggered, this, &ImportMode::open);
    const auto follow = [this] { m_action->setEnabled(!m_project.isClosed()); };
    connect(&m_project, &Project::opened, this, follow);
    connect(&m_project, &Project::changed, this, follow);
    connect(&m_bodies, &ImportedBodies::changed, this, &ImportMode::showInTree);
    connect(&m_tree.processes(), &BodyProcesses::changed, this, &ImportMode::showChosenReferences);
    connect(&m_tree, &ModelTree::moveWanted, this, &ImportMode::move);
    connect(&m_tree, &ModelTree::hideWanted, &m_bodies, &ImportedBodies::setHidden);
    if (auto *steps = host.modes.find<StepEdit>())
        steps->offer(QStringLiteral("import"), [this](const QString &step) { return move(step); });
    m_viewport.setAcceptDrops(true);
    m_viewport.installEventFilter(this);
    showInTree();
    showChosenReferences();
    join(host.modes);
}

QList<SearchEntry> ImportMode::searchEntries() const {
    if (m_project.isClosed())
        return {};
    return {SearchEntry{.id = IMPORT_ENTRY,
                        .name = tr("Import"),
                        .line = tr("Bring in a STEP file as a part, or a mesh to model around"),
                        .otherNames = {tr("STEP"), tr("STL"), tr("OBJ"), tr("3MF"), tr("Open STEP"), tr("Reference")},
                        .key = {},
                        .place = tr("File"),
                        .picture = {},
                        .reason = {}}};
}

bool ImportMode::useEntry(const QString &id) {
    if (id != IMPORT_ENTRY)
        return false;
    open();
    return true;
}

QList<ModeMenuItem> ImportMode::menuItems() const { return {{QStringLiteral("fileMenu"), m_action}}; }

QString ImportMode::askFile() const {
    QStringList patterns;
    for (const auto &ending : endings())
        patterns << QStringLiteral("*.") + ending;
    return QFileDialog::getOpenFileName(m_viewport.window(), tr("Import"), ProjectFiles::folderOf(m_project, m_settings),
                                        tr("STEP files and meshes (%1)").arg(patterns.join(QLatin1Char(' '))));
}

void ImportMode::open() {
    if (m_project.isClosed())
        return;
    if (const auto path = m_ask(); !path.isEmpty())
        bringIn(path);
}

void ImportMode::bringIn(const QString &path) {
    if (m_project.isClosed())
        return;
    m_showModel();
    ImportDialog dialog(m_project, path, m_read, m_viewport.window());
    dialog.exec();
}

/** The files among what is dragged that HackCAD reads. */
QStringList ImportMode::filesIn(const QMimeData &data) const {
    QStringList files;
    if (!m_project.isClosed())
        for (const auto &url : data.urls())
            if (url.isLocalFile() && endings().contains(QFileInfo(url.toLocalFile()).suffix().toLower()))
                files << url.toLocalFile();
    return files;
}

bool ImportMode::eventFilter(QObject *watched, QEvent *event) {
    const auto type = event->type();
    if (watched != &m_viewport || (type != QEvent::DragEnter && type != QEvent::DragMove && type != QEvent::Drop))
        return QObject::eventFilter(watched, event);
    auto &drop = *static_cast<QDropEvent *>(event); // the base of all three
    if (!SketchShelf::sketchIn(*drop.mimeData()).isEmpty() || !LibraryDrag::insertionIn(*drop.mimeData()).part.isEmpty())
        return false; // a card of the Sketches tab, or a library part over an open sketch, which SketchOverlays takes
    const auto files = filesIn(*drop.mimeData());
    if (files.isEmpty() || !(drop.possibleActions() & Qt::CopyAction)) {
        drop.ignore();
        return true;
    }
    drop.setDropAction(Qt::CopyAction); // or the file manager would take the file away
    drop.accept();
    if (type == QEvent::Drop) {
        const bool waits = !m_dropped.isEmpty();
        m_dropped << files;
        if (!waits)
            QTimer::singleShot(0, this, &ImportMode::bringInNext); // the other program waits for the drop to end
    }
    return true;
}

void ImportMode::bringInNext() {
    if (m_dropped.isEmpty())
        return;
    bringIn(m_dropped.first());
    m_dropped.removeFirst();
    if (!m_dropped.isEmpty())
        QTimer::singleShot(0, this, &ImportMode::bringInNext);
}

/** Has the view draw the bodies grey that a member made references by their process (SCR-WOOD-09 S1). */
void ImportMode::showChosenReferences() {
    QSet<QString> chosen;
    for (const auto &body : m_tree.processes().all())
        if (m_tree.processes().isChosenReference(body.id))
            chosen << body.id;
    m_bodies.setChosenReferences(chosen);
}

void ImportMode::showInTree() {
    QHash<QString, ModelTree::Reference> references;
    for (const auto &body : m_bodies.all())
        if (body.isReference)
            references.insert(body.id, {.file = body.file, .isHidden = body.isHidden});
    m_tree.showReferences(references);
}

/** Opens the dialog that moves a reference; false for a step that is none. */
bool ImportMode::move(const QString &step) {
    const auto *body = m_bodies.find(step);
    if (!body || !body->isReference)
        return false;
    MoveReferenceDialog dialog(m_project, *body, m_viewport.window());
    dialog.exec();
    return true;
}
