#include "mate_rows.h"

#include "assembly_work.h"
#include "interface_scale.h"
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

} // namespace

MateRows::MateRows(const Project &project, AssemblyWork &work, QWidget *parent) : QWidget(parent), m_project(project), m_work(work), m_rows(new QListWidget) {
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
    connect(m_rows, &QListWidget::itemDoubleClicked, this, &MateRows::edit);
    connect(m_rows, &QListWidget::customContextMenuRequested, this, [this](const QPoint &at) {
        if (!m_rows->itemAt(at))
            return;
        auto *shown = menu();
        shown->setAttribute(Qt::WA_DeleteOnClose);
        shown->popup(m_rows->viewport()->mapToGlobal(at));
    });
    connect(&work, &AssemblyWork::listChanged, this, &MateRows::list);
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
    const auto parent = m_work.list().groupAt(m_work.open());
    const auto partOf = [this](const MateList::End &end) {
        const auto *part = m_work.list().instance(end.pick["place"_L1].toString()); // the one picked, also inside a sub-assembly
        return part ? part->name : end.instance;
    };
    for (const auto &mate : m_work.mates().mates) {
        if (mate.parent != parent)
            continue;
        const auto range = MateList::rangeOf(mate, m_project);
        const auto type = MatePanel::nameOf(mate.type);
        const auto pair = tr("%1 on %2", "the part that moves and the one it moves on").arg(partOf(mate.moving), partOf(mate.still));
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
    const int count = m_rows->count();
    if (count)
        m_rows->setFixedHeight(m_rows->sizeHintForRow(0) * std::min(count, ROWS) + 2 * m_rows->frameWidth());
    setVisible(count);
    m_isShowing = false;
}

void MateRows::edit() {
    if (const auto mate = current(); !mate.isEmpty())
        QTimer::singleShot(0, this, [this, mate] { emit editWanted(mate); }); // not while the list works with the row
}

void MateRows::remove() {
    if (const auto mate = current(); !mate.isEmpty())
        m_work.run(u"delete_mates"_s, {{"mates"_L1, QJsonArray{mate}}});
}

QMenu *MateRows::menu() {
    auto *menu = new QMenu(this);
    menu->setObjectName(u"mateMenu"_s);
    menu->addAction(tr("Edit joint"), this, &MateRows::edit)->setObjectName(u"mate-edit"_s);
    menu->addSeparator();
    menu->addAction(tr("Delete joint"), this, &MateRows::remove)->setObjectName(u"mate-delete"_s);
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
