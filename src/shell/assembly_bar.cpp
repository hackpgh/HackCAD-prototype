#include "assembly_bar.h"

#include "assembly_work.h"
#include "interface_scale.h"
#include "process_chips.h"
#include "screen_part.h"
#include "tool_bar.h"

#include <QAction>
#include <QHBoxLayout>
#include <QJsonObject>
#include <QKeySequence>
#include <QMenu>

using Qt::StringLiterals::operator""_s;

namespace {

/** A name as a menu shows it, where & marks a key. */
QString inMenu(QString name) { return name.replace(u'&', u"&&"_s); }

} // namespace

AssemblyBar::AssemblyBar(AssemblyWork &work, QWidget *parent)
    : QWidget(parent), m_work(work), m_sources(new QMenu(this)), m_insert(new QAction(tr("Insert"), this)),
      m_joint(new QAction(tr("Joint"), this)),
      m_group(new QAction(tr("New sub-assembly"), this)), m_open(new QAction(tr("Open"), this)), m_dissolve(new QAction(tr("Dissolve"), this)),
      m_export(new QAction(tr("Export assembly"), this)), m_strip(new ToolStrip) {
    nameScreenPart(*this, QLatin1StringView("SCR-ASM-01.E1"), tr("Assembly toolbar"));
    setProperty("takesToolbarPlace", true); // as high as the toolbar it stands for
    const auto name = [](QAction &action, const QString &id, const QString &line) {
        action.setObjectName(id);
        action.setToolTip(tr("%1\n%2").arg(action.text(), line));
    };
    name(*m_insert, u"assembly-insert"_s, tr("Places a part or a sub-assembly of this project once more. A change of the part shows wherever it is placed."));
    name(*m_joint, u"assembly-joint"_s, tr("Joins two placed parts, so that one stays with the other, slides on it or turns about it."));
    m_joint->setShortcut(QKeySequence(Qt::Key_M));
    name(*m_group, u"assembly-group"_s, tr("Puts the chosen parts together, so that they move as one. Without a choice it begins an empty one."));
    name(*m_open, u"assembly-open"_s, tr("Opens the chosen sub-assembly where it stands, to change what is in it. Esc closes it."));
    name(*m_dissolve, u"assembly-dissolve"_s, tr("Takes the chosen sub-assembly apart. Its parts stay where they are."));
    name(*m_export, u"assembly-export"_s, tr("Saves everything that is placed as one STEP file, for other CAD programs."));
    m_sources->setObjectName(u"assembly-sources"_s);
    m_sources->setAccessibleName(tr("What can be placed"));
    m_insert->setMenu(m_sources);
    m_strip->setTools({{.title = {}, .actions = {m_insert, m_joint}}, {.title = {}, .actions = {m_group, m_open, m_dissolve}}, {.title = {}, .actions = {m_export}}}, nullptr);
    auto *layout = new QHBoxLayout(this);
    setScaledMargins(*layout, 6, 0, 6, 0);
    layout->addWidget(m_strip, 1);
    connect(m_sources, &QMenu::aboutToShow, this, &AssemblyBar::listSources);
    connect(m_joint, &QAction::triggered, this, &AssemblyBar::jointWanted);
    connect(m_group, &QAction::triggered, &work, &AssemblyWork::group);
    connect(m_open, &QAction::triggered, &work, [&work] { work.openGroup(work.chosen().value(0)); });
    connect(m_dissolve, &QAction::triggered, &work, &AssemblyWork::dissolve);
    connect(m_export, &QAction::triggered, this, &AssemblyBar::exportWanted);
    connect(&work, &AssemblyWork::listChanged, this, &AssemblyBar::showTools);
    connect(&work, &AssemblyWork::choiceChanged, this, &AssemblyBar::showTools);
    listSources();
    showTools();
}

AssemblyBar::~AssemblyBar() = default;

void AssemblyBar::showTools() {
    m_joint->setEnabled(m_work.list().in(m_work.list().groupAt(m_work.open())).size() > 1);
    m_open->setEnabled(m_work.choseGroup());
    m_dissolve->setEnabled(m_work.choseGroup());
    m_export->setEnabled(!m_work.list().places.isEmpty());
}

/** The parts of the project, then its sub-assemblies; without any the menu says what to do. */
void AssemblyBar::listSources() {
    m_sources->clear();
    const auto &list = m_work.list();
    for (const auto &one : list.sources) {
        auto *action = m_sources->addAction(inMenu(one.name), &m_work, [this, part = one.part] { m_work.insert({{u"part"_s, part}}); });
        if (!one.process.isEmpty())
            action->setIcon(processIcon(one.process, *this));
    }
    if (!list.groups.isEmpty()) {
        m_sources->addSection(tr("Sub-assemblies"));
        for (auto one = list.groups.constBegin(); one != list.groups.constEnd(); ++one)
            m_sources->addAction(inMenu(one->name), &m_work, [this, id = one.key()] { m_work.insert({{u"assembly"_s, id}}); });
    }
    if (m_sources->isEmpty())
        m_sources->addAction(tr("Make a part in Model first, or choose one in the library"))->setEnabled(false);
}

QList<SearchEntry> AssemblyBar::searchEntries(bool isShown) const {
    QList<SearchEntry> entries;
    for (const auto *action : tools()) {
        SearchEntry entry;
        entry.id = action->objectName();
        entry.name = isShown || action == m_export || action == m_group ? action->text() : tr("%1 in the assembly").arg(action->text());
        entry.line = action->toolTip().section(u'\n', 1);
        entry.isHere = isShown;
        if (!isShown)
            entry.reason = tr("Go to Assembly first");
        else if (!action->isEnabled())
            entry.reason = action == m_export ? tr("Place a part first") : action == m_joint ? tr("Place two parts first") : tr("Choose a sub-assembly first");
        else
            entry.place = tr("Assembly");
        entries << entry;
    }
    return entries;
}

bool AssemblyBar::use(const QString &entry) {
    for (auto *action : tools())
        if (action->objectName() == entry) {
            if (action == m_insert)
                m_sources->popup(m_strip->mapToGlobal(QPoint(0, m_strip->height())));
            else
                action->trigger();
            return true;
        }
    return false;
}
