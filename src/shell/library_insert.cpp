#include "library_insert.h"

#include "library_rail.h"
#include "model_tree.h"
#include "project.h"
#include "sketch_command.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QToolTip>
#include <QVersionNumber>
#include <QWidget>

#include <optional>

LibraryInsert::LibraryInsert(Project &project, LibraryRail &rail, ModelTree &tree, QObject *parent)
    : QObject(parent), m_project(project), m_rail(rail), m_tree(tree) {
    connect(&rail, &LibraryRail::insertWanted, this, [this](const LibraryInsertion &insertion) {
        if (!m_rail.isTaken(insertion) && !insert(insertion))
            tell(m_rail);
    });
    connect(&tree, &ModelTree::modeWanted, this, [this](const QString &step, const QString &mode) {
        if (!changeMode(step, mode))
            tell(m_tree);
    });
    connect(&tree, &ModelTree::updateWanted, this, [this](const QString &step) {
        if (!update(step))
            tell(m_tree);
    });
    connect(&rail, &LibraryRail::read, this, &LibraryInsert::showInTree);
    connect(&project, &Project::opened, this, &LibraryInsert::showInTree);
    connect(&project, &Project::changed, this, &LibraryInsert::showInTree);
    showInTree();
}

bool LibraryInsert::insert(const LibraryInsertion &insertion) {
    const auto &parts = m_rail.parts();
    const auto args = parts && !m_project.isClosed() ? arguments(*parts, insertion) : QJsonObject();
    if (args.isEmpty())
        return false;
    if (const auto isPlaced = m_placing ? m_placing(args) : std::nullopt)
        return *isPlaced;
    return m_project.execute(commandText(QStringLiteral("insert_part"), args, newId()));
}

QJsonObject LibraryInsert::arguments(const LibraryParts &parts, const LibraryInsertion &insertion) {
    const auto file = parts.file(insertion.part);
    if (file.isEmpty())
        return {};
    QJsonObject settings;
    for (auto setting = insertion.settings.constBegin(); setting != insertion.settings.constEnd(); ++setting)
        settings.insert(setting.key(), setting.value());
    QJsonObject args{{QStringLiteral("file"), file}, {QStringLiteral("as"), insertion.mode}};
    if (!insertion.size.isEmpty())
        args.insert(QStringLiteral("size"), insertion.size);
    if (!settings.isEmpty())
        args.insert(QStringLiteral("settings"), settings);
    return args;
}

bool LibraryInsert::changeMode(const QString &step, const QString &mode) {
    return m_project.execute(commandText(QStringLiteral("edit_part"), {{QStringLiteral("feature"), step}, {QStringLiteral("as"), mode}}, newId()));
}

namespace {

/** The inserted parts of the project, as the core lists them. */
QJsonArray insertedParts(const Project &project) {
    const auto view = project.isClosed() ? std::nullopt : project.query(QStringLiteral("inserted_parts"));
    return view ? QJsonDocument::fromJson(*view).object()[QLatin1String("parts")].toArray() : QJsonArray();
}

} // namespace

QString LibraryInsert::newer(const QJsonObject &inserted) const {
    const auto &parts = m_rail.parts();
    const auto *part = parts ? parts->part(inserted[QLatin1String("part")].toString()) : nullptr;
    if (!part || QVersionNumber::fromString(part->version) <= QVersionNumber::fromString(inserted[QLatin1String("version")].toString()))
        return {};
    return part->version;
}

bool LibraryInsert::update(const QString &step) {
    for (const auto &value : insertedParts(m_project))
        if (const auto one = value.toObject(); one[QLatin1String("feature")].toString() == step && !newer(one).isEmpty())
            return m_project.execute(commandText(QStringLiteral("update_part"), {{QStringLiteral("file"), m_rail.parts()->file(one[QLatin1String("part")].toString())}}, newId()));
    return false;
}

void LibraryInsert::showInTree() {
    QHash<QString, ModelTree::Inserted> inserted;
    for (const auto &value : insertedParts(m_project)) {
        const auto one = value.toObject();
        inserted.insert(one[QLatin1String("feature")].toString(),
                        {.mode = one[QLatin1String("as")].toString(), .isFree = !one.contains(QLatin1String("joint")), .newer = newer(one),
                         .isBought = one[QLatin1String("bought")].toBool(), .isMachine = one[QLatin1String("machine")].toBool(),
                         .hasMount = one[QLatin1String("mount")].toBool(),
                         .hasStandoffs = one.contains(QLatin1String("foot"))});
    }
    m_tree.showInserted(inserted);
}

/** Shows what the core refused, over the middle of what asked. */
void LibraryInsert::tell(QWidget &where) {
    if (!m_project.problem().isEmpty())
        QToolTip::showText(where.mapToGlobal(where.rect().center()), m_project.problem(), &where);
}
