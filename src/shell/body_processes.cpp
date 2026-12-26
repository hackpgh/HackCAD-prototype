#include "body_processes.h"

#include "interface_scale.h"
#include "process_chips.h"
#include "project.h"
#include "screen_part.h"
#include "selection.h"
#include "sketch_command.h"

#include <QAccessible>
#include <QAccessibleAnnouncementEvent>
#include <QAction>
#include <QComboBox>
#include <QGridLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMenu>
#include <QSignalBlocker>
#include <QToolTip>

#include <algorithm>
#include <utility>

BodyProcesses::BodyProcesses(Project &project, const Selection &selection, QWidget &parent)
    : QObject(&parent), m_project(project), m_selection(selection), m_parent(parent) {
    connect(&project, &Project::changed, this, &BodyProcesses::read);
    read();
}

void BodyProcesses::read() {
    QList<BodyProcess> all;
    const auto view = m_project.query(QStringLiteral("print_processes"));
    for (const auto &value : (view ? QJsonDocument::fromJson(*view).object() : QJsonObject())[QLatin1String("bodies")].toArray())
        all << BodyProcess{.id = value[QLatin1String("id")].toString(),
                           .name = value[QLatin1String("name")].toString(),
                           .part = value[QLatin1String("part")].toString(),
                           .process = value[QLatin1String("process")].toString(),
                           .isFixed = value[QLatin1String("fixed")].toBool()};
    if (all == m_all)
        return;
    m_all = std::move(all);
    emit changed();
}

const BodyProcess *BodyProcesses::find(const QString &id) const {
    const auto found = std::ranges::find(m_all, id, &BodyProcess::id);
    return found == m_all.end() ? nullptr : &*found;
}

bool BodyProcesses::isChosenReference(const QString &id) const {
    const auto *body = find(id);
    return body && !body->isFixed && body->process == QLatin1String("ref");
}

QStringList BodyProcesses::changedWith(const QString &id) const {
    QStringList selected;
    for (const auto &item : m_selection.items())
        if (const auto body = QString::fromStdString(item.body); !selected.contains(body))
            if (const auto *found = find(body); found && !found->isFixed)
                selected << body;
    return selected.contains(id) ? selected : QStringList{id};
}

void BodyProcesses::set(const QStringList &bodies, const QString &process, const QWidget &asked) {
    if (std::ranges::all_of(bodies, [&](const QString &id) { return find(id) && find(id)->process == process; }))
        return;
    const auto at = asked.mapToGlobal(asked.rect().bottomLeft()); // the change may take the chip away
    if (!m_project.execute(commandText(QStringLiteral("set_process"),
                                       {{QStringLiteral("bodies"), QJsonArray::fromStringList(bodies)}, {QStringLiteral("process"), process}}, newId())))
        QToolTip::showText(at, m_project.problem(), &m_parent);
}

void BodyProcesses::fill(QMenu &menu, const QString &id) {
    const auto *body = find(id);
    if (!body)
        return;
    menu.setTitle(tr("Process"));
    menu.setAccessibleName(tr("Process"));
    for (const auto &process : processNames()) {
        auto *action = menu.addAction(processIcon(process, m_parent), processLine(process) + QLatin1Char('\t') + processWord(process), this,
                                      [this, id, process] { set(changedWith(id), process, m_parent); });
        action->setObjectName(QStringLiteral("process-") + process);
        action->setCheckable(true);
        action->setChecked(process == body->process);
        action->setEnabled(!body->isFixed);
        action->setIconVisibleInMenu(true);
    }
    if (body->isFixed) {
        menu.addSeparator();
        menu.addAction(body->process == QLatin1String("ref") ? tr("This is a reference: it is looked at, not made")
                                                             : tr("This is a footprint: only its cuts are made"))
            ->setEnabled(false);
    }
}

void BodyProcesses::openMenu(const ProcessChip &chip) {
    auto *menu = new QMenu(&m_parent);
    menu->setObjectName(QStringLiteral("SCR-WOOD-09.E2"));
    menu->setAttribute(Qt::WA_DeleteOnClose);
    fill(*menu, chip.body());
    menu->popup(chip.mapToGlobal(chip.rect().bottomLeft()));
}

void BodyProcesses::addTo(QMenu &menu, const QString &id) {
    if (!find(id))
        return;
    auto *processes = menu.addMenu(tr("Process"));
    processes->setObjectName(QStringLiteral("process"));
    fill(*processes, id);
}

ProcessFilter::ProcessFilter(const BodyProcesses &processes, QWidget *parent)
    : QWidget(parent), m_processes(processes), m_list(new QComboBox), m_line(new QLabel) {
    auto *form = new QGridLayout(this);
    setScaledMargins(*form, 8, 6, 8, 4);
    setScaledSpacing(*form, 4);
    form->setColumnStretch(1, 1);
    auto *word = new QLabel(tr("Process"));
    word->setBuddy(m_list);
    nameScreenPart(*m_list, QLatin1StringView("SCR-WOOD-09.E3"), tr("Process"));
    m_list->setToolTip(tr("Lists only the bodies that are made this way"));
    m_line->setObjectName(QStringLiteral("processFiltered"));
    m_line->setTextFormat(Qt::RichText);
    m_line->setTextInteractionFlags(Qt::LinksAccessibleByMouse | Qt::LinksAccessibleByKeyboard);
    m_line->setWordWrap(true);
    form->addWidget(word, 0, 0);
    form->addWidget(m_list, 0, 1);
    form->addWidget(m_line, 1, 0, 1, 2);
    connect(m_list, &QComboBox::activated, this, [this](int at) { choose(m_list->itemData(at).toString()); });
    connect(m_line, &QLabel::linkActivated, this, [this] { choose({}); });
    connect(&m_processes, &BodyProcesses::changed, this, &ProcessFilter::read);
    m_line->hide();
    read();
}

/** Offers the processes in use; back to all of them when no body has the chosen one any longer. */
void ProcessFilter::read() {
    QStringList offered;
    for (const auto &process : processNames())
        if (std::ranges::any_of(m_processes.all(), [&](const BodyProcess &body) { return body.process == process; }))
            offered << process;
    setVisible(!offered.isEmpty());
    if (offered == m_offered)
        return;
    m_offered = offered;
    {
        const QSignalBlocker quiet(m_list);
        m_list->clear();
        m_list->addItem(tr("All"), QString());
        for (const auto &process : offered)
            m_list->addItem(processWord(process), process);
        m_list->setCurrentIndex(std::max(0, m_list->findData(m_chosen)));
    }
    if (!offered.contains(m_chosen))
        choose({});
}

void ProcessFilter::choose(const QString &process) {
    if (process == m_chosen)
        return;
    m_chosen = process;
    m_list->setCurrentIndex(std::max(0, m_list->findData(process)));
    const auto shown = tr("Showing %1 only").arg(processWord(process));
    m_line->setText(tr("%1 · %2").arg(shown.toHtmlEscaped(), QStringLiteral("<a href=\"all\">%1</a>").arg(tr("Show all").toHtmlEscaped())));
    m_line->setVisible(!process.isEmpty());
    QAccessibleAnnouncementEvent said(this, process.isEmpty() ? tr("Showing all parts") : shown);
    QAccessible::updateAccessibility(&said);
    emit changed();
}
