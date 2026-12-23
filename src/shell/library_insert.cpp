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
#include <QWidget>

#include <optional>

LibraryInsert::LibraryInsert(Project &project, LibraryRail &rail, ModelTree &tree, QObject *parent)
    : QObject(parent), m_project(project), m_rail(rail), m_tree(tree) {
    connect(&rail, &LibraryRail::insertWanted, this, [this](const LibraryInsertion &insertion) {
        if (!insert(insertion))
            tell(m_rail);
    });
    connect(&tree, &ModelTree::modeWanted, this, [this](const QString &step, const QString &mode) {
        if (!changeMode(step, mode))
            tell(m_tree);
    });
    connect(&project, &Project::opened, this, &LibraryInsert::showInTree);
    connect(&project, &Project::changed, this, &LibraryInsert::showInTree);
    showInTree();
}

bool LibraryInsert::insert(const LibraryInsertion &insertion) {
    const auto &parts = m_rail.parts();
    const auto file = parts ? parts->file(insertion.part) : QString();
    if (m_project.isClosed() || file.isEmpty())
        return false;
    QJsonObject settings;
    for (auto setting = insertion.settings.constBegin(); setting != insertion.settings.constEnd(); ++setting)
        settings.insert(setting.key(), setting.value());
    QJsonObject args{{QStringLiteral("file"), file}, {QStringLiteral("as"), insertion.mode}};
    if (!insertion.size.isEmpty())
        args.insert(QStringLiteral("size"), insertion.size);
    if (!settings.isEmpty())
        args.insert(QStringLiteral("settings"), settings);
    return m_project.execute(commandText(QStringLiteral("insert_part"), args, newId()));
}

bool LibraryInsert::changeMode(const QString &step, const QString &mode) {
    return m_project.execute(commandText(QStringLiteral("edit_part"), {{QStringLiteral("feature"), step}, {QStringLiteral("as"), mode}}, newId()));
}

void LibraryInsert::showInTree() {
    QHash<QString, ModelTree::Inserted> inserted;
    const auto view = m_project.isClosed() ? std::nullopt : m_project.query(QStringLiteral("inserted_parts"));
    if (view)
        for (const auto &value : QJsonDocument::fromJson(*view).object()[QLatin1String("parts")].toArray()) {
            const auto one = value.toObject();
            inserted.insert(one[QLatin1String("feature")].toString(),
                            {.mode = one[QLatin1String("as")].toString(), .isFree = !one.contains(QLatin1String("joint"))});
        }
    m_tree.showInserted(inserted);
}

/** Shows what the core refused, over the middle of what asked. */
void LibraryInsert::tell(QWidget &where) {
    if (!m_project.problem().isEmpty())
        QToolTip::showText(where.mapToGlobal(where.rect().center()), m_project.problem(), &where);
}
