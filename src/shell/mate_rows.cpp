#include "mate_rows.h"

#include "assembly_work.h"
#include "interface_scale.h"
#include "lift_checks.h"
#include "mate_panel.h"
#include "pictures.h"
#include "project.h"
#include "screen_part.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QKeyEvent>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {

/** So many joints are in sight before the list scrolls. */
constexpr int ROWS = 5;
/** Where a row says that it is a link. */
constexpr int LINK = Qt::UserRole + 1;
/** Where a row says that it is about a lift mechanism. */
constexpr int LIFT = Qt::UserRole + 2;

} // namespace

MateRows::MateRows(const Project &project, AssemblyWork &work, const LiftChecks &checks, QWidget *parent)
    : QWidget(parent), m_project(project), m_work(work), m_checks(checks), m_rows(new QListWidget) {
    nameScreenPart(*this, "SCR-ASM-01.E3"_L1, tr("Joints"));
    auto *heading = new QLabel(tr("Joints of the assembly"));
    heading->setObjectName(u"mate-heading"_s);
    heading->setMargin(scaled(4));
    m_rows->setObjectName(u"mate-rows"_s);
    m_rows->setAccessibleName(tr("Joints of the assembly"));
    m_rows->setContextMenuPolicy(Qt::CustomContextMenu);
    m_rows->setUniformItemSizes(true);
    whenScaled(*this, [this] { m_rows->setIconSize({scaled(33), scaled(24)}); });
    m_rows->installEventFilter(this);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(heading);
    layout->addWidget(m_rows);
    connect(m_rows, &QListWidget::itemSelectionChanged, this, [this] {
        const auto *mate = m_isShowing || m_rows->selectedItems().isEmpty() ? nullptr : m_work.mates().mate(current());
        if (mate)
            m_work.choose({AssemblyList::join(m_work.open(), mate->moving.instance)});
    });
    connect(m_rows, &QListWidget::itemDoubleClicked, this, [this] {
        if (!isLink() && !isLift())
            edit();
    });
    connect(m_rows, &QListWidget::itemClicked, this, [this] {
        if (isLink() || isLift())
            edit();
    });
    connect(m_rows, &QListWidget::customContextMenuRequested, this, [this](const QPoint &at) {
        if (!m_rows->itemAt(at))
            return;
        auto *shown = menu();
        shown->setAttribute(Qt::WA_DeleteOnClose);
        shown->popup(m_rows->viewport()->mapToGlobal(at));
    });
    connect(&work, &AssemblyWork::listChanged, this, &MateRows::list);
    connect(&checks, &LiftChecks::changed, this, &MateRows::list);
    connect(&work, &AssemblyWork::choiceChanged, this, [this] {
        if (m_rows->property("open").toString() != m_work.open())
            list();
    });
    list();
}

QString MateRows::current() const { return m_rows->currentItem() ? m_rows->currentItem()->data(Qt::UserRole).toString() : QString(); }

void MateRows::list() {
    const auto was = current();
    m_isShowing = true;
    m_rows->clear();
    m_rows->setProperty("open", m_work.open());
    listLifts(was);
    const auto parent = m_work.list().groupAt(m_work.open());
    for (const auto &mate : m_work.mates().mates) {
        if (mate.parent != parent)
            continue;
        const auto range = MateList::rangeOf(mate, m_project);
        const auto type = MatePanel::nameOf(mate.type);
        const auto pair = m_work.pairOf(mate);
        auto words = range.isEmpty() ? type : tr("%1 · %2", "a joint and how far it moves").arg(type, range);
        auto spoken = range.isEmpty() ? tr("%1, %2", "a joint and its two parts").arg(type, pair)
                                      : tr("%1, %2, %3", "a joint, its two parts, and how far it moves").arg(type, pair, QString(range).replace(u" mm"_s, tr(" millimetres")).replace(u"°"_s, tr(" degrees")));
        for (const auto &note : {mate.automatic ? tr("added automatically") : QString(), mate.notNeeded ? tr("not needed") : QString(), mate.problem.isEmpty() ? QString() : tr("cannot be held")})
            if (!note.isEmpty()) {
                words += u" · "_s + note;
                spoken += u", "_s + note;
            }
        auto *row = new QListWidgetItem(pictureIcon(u"mate-"_s + mate.type), pair + u'\n' + words, m_rows);
        row->setData(Qt::UserRole, mate.id);
        row->setData(Qt::AccessibleTextRole, spoken);
        row->setToolTip(!mate.problem.isEmpty() ? mate.problem : mate.notNeeded ? tr("Other joints hold these parts already. It can go without a change.") : spoken);
        if (mate.id == was)
            m_rows->setCurrentItem(row);
    }
    listLinks(parent, was);
    const int count = m_rows->count();
    if (count)
        m_rows->setFixedHeight(m_rows->sizeHintForRow(0) * std::min(count, ROWS) + 2 * m_rows->frameWidth());
    setVisible(count);
    m_isShowing = false;
}

void MateRows::listLinks(const QString &parent, const QString &was) {
    for (const auto &link : m_work.links().links) {
        if (link.parent != parent)
            continue;
        const auto way = link.problem.isEmpty() ? link.ratio : link.isWhole ? tr("moves nothing") : tr("incomplete");
        auto *row = new QListWidgetItem(pictureIcon(link.problem.isEmpty() ? u"link-"_s + link.kind : u"link-broken"_s),
                                        link.name + u'\n' + tr("Link · %1", "a link and its ratio, or what is wrong").arg(way), m_rows);
        row->setData(Qt::UserRole, link.id);
        row->setData(LINK, true);
        row->setData(Qt::AccessibleTextRole, tr("%1, link, %2").arg(link.name, way));
        row->setToolTip(link.problem.isEmpty() ? tr("Click to see how it moves, and to change it") : link.problem);
        if (link.id == was)
            m_rows->setCurrentItem(row);
    }
}

/** While the weights are worked out again, the last warnings stay and say so. */
void MateRows::listLifts(const QString &was) {
    for (const auto &value : m_checks.checks()) {
        const auto check = value.toObject();
        if (check["result"_L1].toString() == "good"_L1)
            continue;
        const auto name = check["name"_L1].toString(), id = check["instances"_L1].toArray().first().toString();
        const auto title = m_checks.isCurrent() ? LiftChecks::titleOf(check) : tr("Working out the weight…");
        auto *row = new QListWidgetItem(pictureIcon(u"link-broken"_s), name + u'\n' + tr("%1 · range %2", "what is wrong, and the range of the springs").arg(title, check["range"_L1].toString()), m_rows);
        row->setData(Qt::UserRole, id);
        row->setData(LIFT, true);
        row->setData(Qt::AccessibleTextRole, tr("Warning, %1, %2", "a lift mechanism and what is wrong").arg(name, title));
        row->setToolTip(m_checks.isCurrent() ? check["words"_L1].toString() : title);
        if (id == was)
            m_rows->setCurrentItem(row);
    }
}

bool MateRows::isLift() const { return m_rows->currentItem() && m_rows->currentItem()->data(LIFT).toBool(); }
bool MateRows::isLink() const { return m_rows->currentItem() && m_rows->currentItem()->data(LINK).toBool(); }

void MateRows::edit() {
    const auto id = current();
    if (isLift())
        QTimer::singleShot(0, this, [this, id] { emit liftWanted(id); });
    else if (!id.isEmpty())
        QTimer::singleShot(0, this, [this, id, isOne = isLink()] { isOne ? emit linkWanted(id) : emit editWanted(id); }); // not while the list works with the row
}

void MateRows::remove() {
    const auto id = current();
    if (!id.isEmpty() && !isLift() && (isLink() || m_work.mayRemoveMates({id})))
        m_work.run(isLink() ? u"delete_links"_s : u"delete_mates"_s, {{isLink() ? "links"_L1 : "mates"_L1, QJsonArray{id}}});
}

QMenu *MateRows::menu() {
    auto *menu = new QMenu(this);
    menu->setObjectName(u"mateMenu"_s);
    if (isLift()) {
        menu->addAction(tr("Lift mechanism…"), this, &MateRows::edit)->setObjectName(u"lift-check"_s);
        return menu;
    }
    menu->addAction(isLink() ? tr("Edit link") : tr("Edit joint"), this, &MateRows::edit)->setObjectName(u"mate-edit"_s);
    if (const auto *mate = isLink() ? nullptr : m_work.mates().mate(current()); mate && LinkList::drivenWay(*mate))
        menu->addAction(tr("Drive joint"), this, [this, id = mate->id] { emit driveWanted(id); })->setObjectName(u"mate-drive"_s);
    if (!isLink())
        menu->addAction(tr("Interface sketch"), this, [this, id = current()] { emit interfaceWanted(id); })->setObjectName(u"SCR-SKETCH-08.E1"_s);
    menu->addSeparator();
    menu->addAction(isLink() ? tr("Delete link") : tr("Delete joint"), this, &MateRows::remove)->setObjectName(u"mate-delete"_s);
    return menu;
}

bool MateRows::eventFilter(QObject *watched, QEvent *event) {
    if (watched != m_rows || event->type() != QEvent::KeyPress)
        return QWidget::eventFilter(watched, event);
    const int key = static_cast<const QKeyEvent &>(*event).key();
    if (key == Qt::Key_Return || key == Qt::Key_Enter)
        edit();
    else if (key == Qt::Key_Delete || key == Qt::Key_Backspace)
        remove();
    else
        return QWidget::eventFilter(watched, event);
    return true;
}
