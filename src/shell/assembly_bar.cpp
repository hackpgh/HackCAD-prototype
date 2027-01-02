#include "assembly_bar.h"

#include "assembly_work.h"
#include "interface_scale.h"
#include "pictures.h"
#include "process_chips.h"
#include "screen_part.h"
#include "tool_bar.h"

#include <QAction>
#include <QHBoxLayout>
#include <QJsonObject>
#include <QKeySequence>
#include <QMenu>
#include <QToolButton>

#include <algorithm>
#include <utility>

using Qt::StringLiterals::operator""_s;

namespace {

/** A name as a menu shows it, where & marks a key. */
QString inMenu(QString name) { return name.replace(u'&', u"&&"_s); }

} // namespace

AssemblyBar::AssemblyBar(AssemblyWork &work, QWidget *parent)
    : QWidget(parent), m_work(work), m_sources(new QMenu(this)), m_kinds(new QMenu(this)), m_insert(new QAction(tr("Insert"), this)),
      m_joint(new QAction(tr("Joint"), this)), m_position(new QAction(tr("Position"), this)),
      m_links(new QAction(tr("Links"), this)), m_gears(new QAction(tr("Make gears"), this)),
      m_group(new QAction(tr("New sub-assembly"), this)), m_open(new QAction(tr("Open"), this)), m_dissolve(new QAction(tr("Dissolve"), this)),
      m_motion(new QAction(tr("Motion"), this)), m_explode(new QAction(tr("Explode"), this)), m_interference(new QAction(tr("Interference"), this)),
      m_bill(new QAction(tr("Print BOM"), this)),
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
    name(*m_position, u"assembly-position"_s, tr("Places a part by rules such as centred on, lined up with or 10 mm from another part. They hold when that part changes."));
    name(*m_group, u"assembly-group"_s, tr("Puts the chosen parts together, so that they move as one. Without a choice it begins an empty one."));
    name(*m_open, u"assembly-open"_s, tr("Opens the chosen sub-assembly where it stands, to change what is in it. Esc closes it."));
    name(*m_dissolve, u"assembly-dissolve"_s, tr("Takes the chosen sub-assembly apart. Its parts stay where they are."));
    name(*m_explode, u"assembly-explode"_s, tr("Pulls the parts apart in the order in which they go together. The assembly itself stays as it is."));
    name(*m_motion, u"assembly-motion"_s, tr("Moves the joints to test them: full travel, one turn of a motor, and whether parts run into each other."));
    name(*m_interference, u"assembly-interference"_s, tr("Finds parts that share volume, so that they would not fit together."));
    name(*m_bill, u"assembly-bom"_s, tr("Shows the bill of materials: what to print, cut, machine and buy, and how many of each."));
    name(*m_export, u"assembly-export"_s, tr("Saves everything that is placed as one STEP file, for other CAD programs."));
    m_sources->setObjectName(u"assembly-sources"_s);
    m_sources->setAccessibleName(tr("What can be placed"));
    m_insert->setMenu(m_sources);
    name(*m_links, u"assembly-links"_s, tr("Lets one joint move another, as gears, a belt, a lead screw or a rack do, or puts a motor on a joint."));
    listLinks();
    name(*m_gears, u"assembly-gears"_s, tr("Makes two gears that fit each other, for a ratio such as 3 : 1, with the joints that they turn on."));
    m_strip->setTools({{.title = {}, .actions = {m_insert, m_joint, m_position, m_links, m_gears}},
                       {.title = {}, .actions = {m_group, m_open, m_dissolve}},
                       {.title = {}, .actions = {m_motion, m_explode, m_interference, m_bill}},
                       {.title = {}, .actions = {m_export}}},
                      nullptr);
    for (auto *button : m_strip->findChildren<QToolButton *>())
        if (button->defaultAction() == m_links)
            nameScreenPart(*button, QLatin1StringView("SCR-MOTION-02.E1"), m_links->text());
    auto *layout = new QHBoxLayout(this);
    setScaledMargins(*layout, 6, 0, 6, 0);
    layout->addWidget(m_strip, 1);
    connect(m_sources, &QMenu::aboutToShow, this, &AssemblyBar::listSources);
    connect(m_joint, &QAction::triggered, this, &AssemblyBar::jointWanted);
    connect(m_position, &QAction::triggered, this, &AssemblyBar::positionWanted);
    connect(m_gears, &QAction::triggered, this, &AssemblyBar::gearsWanted);
    connect(m_group, &QAction::triggered, &work, &AssemblyWork::group);
    connect(m_open, &QAction::triggered, &work, [&work] { work.openGroup(work.chosen().value(0)); });
    connect(m_dissolve, &QAction::triggered, &work, &AssemblyWork::dissolve);
    connect(m_explode, &QAction::triggered, this, &AssemblyBar::explodeWanted);
    connect(m_motion, &QAction::triggered, this, &AssemblyBar::motionWanted);
    connect(m_interference, &QAction::triggered, this, &AssemblyBar::interferenceWanted);
    connect(m_bill, &QAction::triggered, this, &AssemblyBar::billWanted);
    connect(m_export, &QAction::triggered, this, &AssemblyBar::exportWanted);
    connect(&work, &AssemblyWork::listChanged, this, &AssemblyBar::showTools);
    connect(&work, &AssemblyWork::choiceChanged, this, &AssemblyBar::showTools);
    listSources();
    showTools();
}

AssemblyBar::~AssemblyBar() = default;

void AssemblyBar::listLinks() {
    m_kinds->setObjectName(u"assembly-kinds"_s);
    m_kinds->setAccessibleName(tr("Links"));
    auto *belt = m_kinds->addAction(pictureIcon(u"link-belt"_s), LinkList::nameOf(u"belt"_s), this, &AssemblyBar::beltWanted);
    belt->setObjectName(u"belt-drive"_s);
    belt->setToolTip(tr("A GT2 belt round the pulley of a motor and an idler, with its length worked out"));
    m_kinds->addSeparator();
    const std::pair<QString, QString> kinds[] = {{u"gears"_s, tr("One gear turns another, by their teeth")},
                                                {u"belt"_s, tr("A pulley moves a slide or turns another pulley, by the pitch of the belt and the teeth")},
                                                {u"screw"_s, tr("A turning screw moves its nut, by the pitch and the starts")},
                                                {u"rack"_s, tr("A gear moves a rack, by the module and the teeth")}};
    for (const auto &[kind, line] : kinds) {
        const auto name = kind == u"belt"_s ? tr("Belt between two joints") : LinkList::nameOf(kind);
        auto *action = m_kinds->addAction(pictureIcon(u"link-"_s + kind), name, this, [this, kind] { emit linkWanted(kind); });
        action->setObjectName(u"link-"_s + kind);
        action->setToolTip(line);
    }
    m_kinds->addSeparator();
    auto *motor = m_kinds->addAction(pictureIcon(u"link-motor"_s), tr("Motor"), this, &AssemblyBar::motorWanted);
    motor->setObjectName(u"link-motor"_s);
    motor->setToolTip(tr("Turns or slides one joint, by hand or at a speed"));
    m_kinds->setToolTipsVisible(true);
    m_links->setMenu(m_kinds);
}

void AssemblyBar::showTools() {
    const auto parent = m_work.list().groupAt(m_work.open());
    m_links->setEnabled(std::ranges::any_of(m_work.mates().mates, [&](const auto &mate) { return mate.parent == parent && LinkList::drivenWay(mate); }));
    const auto placed = m_work.list().in(parent).size();
    m_joint->setEnabled(placed > 1);
    m_position->setEnabled(placed > 0); // one part can be locked where it is
    m_open->setEnabled(m_work.choseGroup());
    m_dissolve->setEnabled(m_work.choseGroup());
    const bool isPlaced = !m_work.list().places.isEmpty();
    for (auto *action : {m_gears, m_motion, m_explode, m_bill, m_export})
        action->setEnabled(isPlaced);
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
        entry.name = isShown || action == m_export || action == m_group || action == m_motion || action == m_explode || action == m_interference || action == m_bill ? action->text() : tr("%1 in the assembly").arg(action->text());
        entry.line = action->toolTip().section(u'\n', 1);
        entry.isHere = isShown;
        if (!isShown)
            entry.reason = tr("Go to Assembly first");
        else if (!action->isEnabled())
            entry.reason = action == m_export || action == m_motion || action == m_explode || action == m_bill || action == m_gears || action == m_position ? tr("Place a part first") : action == m_joint ? tr("Place two parts first") : action == m_links ? tr("Join two parts first, so that one turns or slides") : tr("Choose a sub-assembly first");
        else
            entry.place = tr("Assembly");
        entries << entry;
    }
    return entries;
}

bool AssemblyBar::use(const QString &entry) {
    for (auto *action : tools())
        if (action->objectName() == entry) {
            if (auto *menu = action->menu())
                menu->popup(m_strip->mapToGlobal(QPoint(0, m_strip->height())));
            else
                action->trigger();
            return true;
        }
    return false;
}
