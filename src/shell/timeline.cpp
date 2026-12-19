#include "timeline.h"

#include "interface_scale.h"
#include "screen_part.h"
#include "sketch_command.h"
#include "step_pictures.h"
#include "theme.h"
#include "timeline_step.h"

#include <QApplication>
#include <QEvent>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QToolButton>

#include <algorithm>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

using namespace Qt::StringLiterals;

namespace {

/** The whole body that a feature made. */
render::Item bodyOf(const QString &feature) { return {feature.toStdString(), render::Kind::body, 0}; }

/** Whether what was typed for a value is more than a number with its unit, so that it is worth showing: `lid`, `2 * wall`. */
bool isFormula(const QString &typed) {
    static const QRegularExpression unit(QStringLiteral(R"(\s*(mm|cm|m|in|ft|")\s*$)"));
    auto rest = typed;
    rest.remove(unit);
    return rest.contains(QRegularExpression(QStringLiteral("[A-Za-z_]")));
}

} // namespace

QList<HistoryPart> readHistory(const QByteArray &view) {
    QList<HistoryPart> parts;
    for (const auto &partValue : QJsonDocument::fromJson(view).object().value(u"parts").toArray()) {
        const auto part = partValue.toObject();
        HistoryPart read{.id = part.value(u"id").toString(), .marker = part.value(u"marker").toInt(), .steps = {}};
        for (const auto &stepValue : part.value(u"steps").toArray()) {
            const auto step = stepValue.toObject();
            const auto value = step.value(u"value").toObject();
            HistoryStep one{.id = step.value(u"id").toString(),
                            .type = step.value(u"type").toString(),
                            .name = step.value(u"name").toString(),
                            .suppressed = step.value(u"suppressed").toBool(),
                            .free = step.value(u"free").toBool(),
                            .field = value.value(u"name").toString(),
                            .mm = value.value(u"mm").toDouble(),
                            .formula = value.value(u"formula").toString(),
                            .needs = {},
                            .needed = {}};
            for (const auto &need : step.value(u"needs").toArray()) {
                one.needs << need.toObject().value(u"id").toString();
                one.needed << need.toObject().value(u"what").toString();
            }
            read.steps << one;
        }
        parts << read;
    }
    return parts;
}

Timeline::Timeline(Project &project, Selection &selection, QWidget *parent)
    : QWidget(parent), m_project(project), m_selection(selection), m_view(new QScrollArea), m_steps(new QWidget), m_bar(new QWidget),
      m_toEnd(new QToolButton), m_pictureToggle(new QToolButton), m_empty(new QLabel(tr("No steps yet · Click a plane and press S to sketch"))), m_insert(new QWidget) {
    nameScreenPart(*this, QLatin1StringView("SCR-SHELL-02.E11"), tr("History timeline"));
    auto *layout = new QHBoxLayout(this);
    setScaledMargins(*layout, 8, 2, 8, 2);
    auto *heading = new QLabel(tr("History"));
    auto bold = heading->font();
    bold.setBold(true);
    heading->setFont(bold);
    layout->addWidget(heading);
    m_view->setFrameShape(QFrame::NoFrame);
    m_view->setWidgetResizable(true);
    m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff); // the bar is kept in view, and Tab reaches all steps
    m_view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_view->setFocusPolicy(Qt::NoFocus);
    m_row = new QHBoxLayout(m_steps);
    m_row->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*m_row, 4);
    m_empty->setObjectName(QStringLiteral("SCR-MODEL-02.S1"));
    m_empty->setForegroundRole(QPalette::PlaceholderText);
    m_row->addWidget(m_empty);
    m_bar->setObjectName(QStringLiteral("rollbackBar"));
    m_bar->setToolTip(tr("Rollback bar: drag it between the steps"));
    m_bar->setCursor(Qt::SplitHCursor);
    m_bar->setBackgroundRole(QPalette::Highlight);
    m_bar->setAutoFillBackground(true);
    m_bar->installEventFilter(this);
    setScaledFixedSize(*m_bar, {4, 22});
    m_toEnd->setObjectName(QStringLiteral("rollToEnd"));
    m_toEnd->setText(QStringLiteral("⇥"));
    m_toEnd->setAutoRaise(true);
    m_toEnd->setToolTip(tr("Roll to end: build every step"));
    m_toEnd->setAccessibleName(tr("Roll to end"));
    connect(m_toEnd, &QToolButton::clicked, this, &Timeline::rollToEnd);
    m_row->addWidget(m_bar);
    m_row->addWidget(m_toEnd);
    m_row->addStretch();
    m_insert->setObjectName(QStringLiteral("insertionMark"));
    m_insert->setParent(m_steps);
    m_insert->setAutoFillBackground(true);
    m_insert->hide();
    m_view->setWidget(m_steps);
    layout->addWidget(m_view, 1);
    m_pictureToggle->setObjectName(QStringLiteral("pictureToggle")); // SCR-MODEL-02 E7: small, at the right end
    m_pictureToggle->setAutoRaise(true);
    m_pictureToggle->setText(tr("Show step pictures"));
    connect(m_pictureToggle, &QToolButton::clicked, this, [this] { emit picturesWanted(m_pictures == nullptr); });
    layout->addWidget(m_pictureToggle, 0, Qt::AlignBottom);
    connect(m_view->horizontalScrollBar(), &QScrollBar::valueChanged, this, [this] {
        if (picturesOn())
            m_pictures->setFirst(visibleSteps());
    });
    whenScaled(*this, [this] {
        fitRoom();
        fitHeight();
        m_view->horizontalScrollBar()->setValue(0); // as when the window opens at this size
        keepBarInView();
    });
    connect(&project, &Project::changed, this, &Timeline::read);
    connect(&selection, &Selection::changed, this, [this] {
        for (const auto &item : m_selection.items()) // the part of what was chosen comes to the timeline
            for (const auto &part : m_parts)
                if (std::ranges::any_of(part.steps, [&](const HistoryStep &step) { return step.id.toStdString() == item.body; })) {
                    showPart(part.id);
                    break;
                }
        showSelection();
    });
    read();
}

Timeline::~Timeline() = default;

void Timeline::read() {
    m_refusal.clear();
    const auto view = m_project.query(QStringLiteral("history"));
    auto before = std::exchange(m_parts, view ? readHistory(*view) : QList<HistoryPart>{});
    for (const auto &part : m_parts) { // a part that is new or has a new step is where the work goes on
        const auto old = std::ranges::find(before, part.id, &HistoryPart::id);
        if (old == before.end() ? !before.isEmpty() || m_part.isEmpty() : part.steps.size() > old->steps.size())
            m_part = part.id;
    }
    const bool isKnown = std::ranges::any_of(m_parts, [this](const HistoryPart &part) { return part.id == m_part; });
    if (!isKnown) // the last part, until another one is chosen
        m_part = m_parts.isEmpty() ? QString() : m_parts.last().id;
    showSteps();
}

void Timeline::showPart(const QString &part) {
    if (part == m_part || !std::ranges::any_of(m_parts, [&](const HistoryPart &one) { return one.id == part; }))
        return;
    m_part = part;
    showSteps();
}

const HistoryPart *Timeline::shownPart() const {
    const auto found = std::ranges::find(m_parts, m_part, &HistoryPart::id);
    return found == m_parts.end() ? nullptr : &*found;
}

const HistoryStep *Timeline::find(const QString &step) const {
    for (const auto &part : m_parts)
        for (const auto &one : part.steps)
            if (one.id == step)
                return &one;
    return nullptr;
}

bool Timeline::isRolledBack() const {
    const auto *part = shownPart();
    return part && part->marker < part->steps.size();
}

std::optional<QString> Timeline::hint() const {
    if (isDragging())
        return m_landingHint;
    if (!m_refusal.isEmpty())
        return m_refusal;
    if (isRolledBack())
        return tr("New steps go here · Roll to end to see the finished part");
    return {};
}

/** Builds the buttons again when what they show has changed. */
void Timeline::showSteps() {
    emit partShown(m_part);
    const auto *part = shownPart();
    QByteArray shown = m_part.toUtf8();
    if (part) {
        shown += QByteArray::number(part->marker) + m_project.units().id.toUtf8();
        for (const auto &step : part->steps)
            shown += '|' + step.id.toUtf8() + step.name.toUtf8() + char('0' + step.suppressed) + char('0' + step.free) +
                     QByteArray::number(step.mm) + step.formula.toUtf8() + step.needs.join(u',').toUtf8();
    }
    if (shown == m_shown)
        return;
    m_shown = shown;
    stopDragging();
    for (auto *button : std::exchange(m_buttons, {})) {
        button->hide();
        button->setParent(nullptr);
        button->deleteLater();
    }
    m_order.clear();
    m_empty->setVisible(!part || part->steps.isEmpty());
    if (!part) {
        m_bar->hide();
        m_toEnd->hide();
        fitHeight();
        emit hintChanged();
        return;
    }
    // The steps that use a free sketch first, which have the dot too (R-HIST-008 C7).
    QStringList free;
    for (const auto &step : part->steps)
        if (step.free)
            free << step.id;
    QStringList dotted = free;
    for (const auto &sketch : free)
        for (const auto &step : part->steps)
            if (step.needs.contains(sketch)) {
                dotted << step.id;
                break;
            }
    QString partName;
    for (const auto &one : m_project.parts())
        if (one.id == part->id)
            partName = one.name;
    const auto count = int(part->steps.size());
    for (int i = 0; i < count; ++i) {
        const auto &step = part->steps[i];
        auto text = step.name;
        QString spoken = step.name;
        if (!step.field.isEmpty()) {
            const auto value = m_project.show(step.mm).text;
            text += QStringLiteral(" · ") + (isFormula(step.formula) ? step.formula + QStringLiteral(" = ") + value : value);
            spoken += QStringLiteral(", ") + step.field + u' ' + value + u' ' + (m_project.units().id == u"mm" ? u"mm"_s : u"in"_s);
        }
        auto description = tr("%1 in %2").arg(step.name, partName);
        if (dotted.contains(step.id))
            description += u'\n' + tr("%1 is partly free").arg(step.free ? step.name : find(free.first())->name);
        auto *button = new TimelineStep(text, description);
        button->setObjectName(QStringLiteral("step-") + step.id);
        button->setFree(dotted.contains(step.id));
        button->setAccessibleName(tr("%1, step %2 of %3").arg(spoken).arg(i + 1).arg(count));
        button->setContextMenuPolicy(Qt::DefaultContextMenu);
        button->installEventFilter(this);
        if (i >= part->marker) { // after the bar: faded, as it is not built (S2)
            auto *fade = new QGraphicsOpacityEffect(button);
            fade->setOpacity(0.45);
            button->setGraphicsEffect(fade);
            button->setAccessibleName(button->accessibleName() + tr(", after the rollback bar"));
        }
        button->setShowsPicture(picturesOn());
        connect(button, &QToolButton::clicked, this, [this, id = step.id] { choose(id); });
        m_row->insertWidget(i + (i >= part->marker ? 1 : 0), button); // the empty text stays first and hidden
        m_buttons[step.id] = button;
        m_order << step.id;
    }
    // The bar after the last step that is built; Roll to end beside it only while it is not at the end.
    m_row->removeWidget(m_bar);
    m_row->removeWidget(m_toEnd);
    m_row->insertWidget(1 + part->marker, m_bar);
    m_row->insertWidget(2 + part->marker, m_toEnd);
    m_bar->setVisible(count > 0);
    m_toEnd->setVisible(part->marker < count);
    showMarks(m_marks);
    showSelection();
    showPictures();
    fitHeight();
    keepBarInView();
    emit hintChanged();
}

/** Once the steps have their new places, scrolls the bar into sight, and asks for the pictures of the steps then in sight. */
void Timeline::keepBarInView() {
    QTimer::singleShot(0, m_bar, [this] {
        QCoreApplication::sendPostedEvents(nullptr, QEvent::LayoutRequest); // the bar's place after all layouts have changed
        if (m_bar->isHidden()) // no steps: the row starts with its message, and a hidden bar's place is that of an earlier layout
            m_view->horizontalScrollBar()->setValue(0);
        else
            m_view->ensureWidgetVisible(m_bar);
        if (picturesOn())
            m_pictures->setFirst(visibleSteps());
    });
}

void Timeline::showSelection() {
    for (auto it = m_buttons.cbegin(); it != m_buttons.cend(); ++it)
        it.value()->setChecked(it.key() == m_open || m_selection.contains(bodyOf(it.key())));
    for (auto it = m_buttons.cbegin(); it != m_buttons.cend(); ++it)
        it.value()->setEdited(it.key() == m_edited);
}

void Timeline::showMarks(const StepMarks &marks) {
    m_marks = marks;
    const auto *part = shownPart();
    for (auto it = m_buttons.cbegin(); it != m_buttons.cend(); ++it) {
        auto mark = marks.constFind(it.key());
        const auto *step = find(it.key());
        if (mark != marks.constEnd())
            it.value()->setMark(*mark);
        else if (step && step->suppressed) // also after the bar, where nothing is built
            it.value()->setMark(StepMark{StepMark::Kind::Suppressed, tr("Suppressed · right-click to switch on")});
        else
            it.value()->setMark(std::nullopt);
        if (mark != marks.constEnd() && part) { // the state is said last: "Shell 1, wall 2 mm, step 4 of 7, failed" (A2)
            auto name = it.value()->accessibleName().section(tr(", after the rollback bar"), 0, 0);
            static const QHash<StepMark::Kind, QString> said{{StepMark::Kind::Failed, tr("failed")},
                                                             {StepMark::Kind::NotBuilt, tr("not built")},
                                                             {StepMark::Kind::Check, tr("to check")},
                                                             {StepMark::Kind::Suppressed, tr("suppressed")}};
            if (const auto state = said.value(mark->kind); !name.endsWith(u", "_s + state))
                it.value()->setAccessibleName(name + u", "_s + state);
        }
    }
}

void Timeline::showOpen(const QString &sketch) {
    m_open = sketch;
    showSelection();
}

/** Marks the steps that need the hovered one (E8), and only while it is hovered. */
void Timeline::showHover(const QString &step) {
    for (auto it = m_buttons.cbegin(); it != m_buttons.cend(); ++it) {
        const auto *one = find(it.key());
        it.value()->setLinked(!step.isEmpty() && one && one->needs.contains(step));
    }
}

bool Timeline::run(const QString &type, const QJsonObject &args) {
    if (m_project.execute(commandText(type, args, newId())))
        return true;
    m_refusal = m_project.problem(); // said in the hint bar until the next change, so that no key or drop does nothing unseen
    emit hintChanged();
    return false;
}

/** A click: selects what the step made and rolls the part back to it (C6); where the bar already stands nothing changes. */
void Timeline::choose(const QString &step) {
    if (m_clickHandler && m_clickHandler(step)) {
        showSelection();
        return;
    }
    emit partChosen(m_part);
    m_selection.set({bodyOf(step)});
    showSelection(); // a second click unchecks the button but changes no selection
    if (const auto *part = shownPart(); part && m_order.indexOf(step) + 1 != part->marker)
        rollBackTo(step);
    else
        emit stepsChosen(m_part, {step}, false);
}

void Timeline::rollBackTo(const QString &step) {
    const auto at = m_order.indexOf(step);
    const auto *part = shownPart();
    if (!part || at < 0)
        return;
    const QString chosen = step; // the steps are read again meanwhile
    const bool rolled = run(QStringLiteral("roll_back"), {{u"part"_s, m_part}, {u"at"_s, at + 1 == part->steps.size() ? u"end"_s : step}});
    emit stepsChosen(m_part, {chosen}, rolled);
}

void Timeline::rollToEnd() {
    if (isRolledBack() && run(QStringLiteral("roll_back"), {{u"part"_s, m_part}, {u"at"_s, u"end"_s}}))
        emit stepsChosen(m_part, {}, true);
}

/** A double-click or Enter: opens a sketch, or the panel of another step. */
void Timeline::edit(const QString &step) {
    const auto *one = find(step);
    if (!one)
        return;
    if (one->type == u"sketch")
        QTimer::singleShot(0, this, [this, step] { emit openWanted(step); }); // not while the button works
    else
        QTimer::singleShot(0, this, [this, step] { emit editWanted(step); }); // its panel, in StepEdit (R-HIST-013)
}

/** The steps that a change of this one takes with it: all that are chosen, when it is one of them (R-HIST-009 C4). */
QStringList Timeline::chosenWith(const QString &step) const {
    QStringList chosen;
    for (const auto &id : m_order)
        if (m_selection.contains(bodyOf(id)))
            chosen << id;
    return chosen.contains(step) ? chosen : QStringList{step};
}

/** The names of the steps that need this one. */
QStringList Timeline::users(const QString &step) const {
    QStringList names;
    for (const auto &part : m_parts)
        for (const auto &one : part.steps)
            if (one.needs.contains(step))
                names << one.name;
    return names;
}

void Timeline::suppress(const QString &step) {
    const auto *one = find(step);
    if (!one)
        return;
    QJsonArray ids;
    for (const auto &id : chosenWith(step))
        ids << id;
    run(QStringLiteral("suppress_steps"), {{u"features"_s, ids}, {u"suppressed"_s, !one->suppressed}});
}

void Timeline::remove(const QString &step) {
    const auto *one = find(step);
    if (!one)
        return;
    const auto using_ = users(step);
    if (!using_.isEmpty()) {
        QMessageBox ask(QMessageBox::Question, tr("Delete %1").arg(one->name),
                        (using_.size() == 1 ? tr("%1 uses %2. Delete it anyway?") : tr("%1 use %2. Delete it anyway?"))
                            .arg(QLocale().createSeparatedList(using_), one->name),
                        QMessageBox::NoButton, window());
        ask.setObjectName(QStringLiteral("SCR-MODEL-02.I7"));
        auto *erase = ask.addButton(tr("Delete"), QMessageBox::DestructiveRole);
        auto *off = ask.addButton(tr("Suppress instead"), QMessageBox::ActionRole);
        ask.addButton(QMessageBox::Cancel);
        ask.setDefaultButton(QMessageBox::Cancel);
        ask.exec();
        if (ask.clickedButton() == off) {
            if (!one->suppressed)
                run(QStringLiteral("suppress_steps"), {{u"features"_s, QJsonArray{step}}, {u"suppressed"_s, true}});
            return;
        }
        if (ask.clickedButton() != erase)
            return;
    }
    run(QStringLiteral("delete_feature"), {{u"feature"_s, step}});
}

/** Renames a step in place: a field over its button, Enter keeps the name, Esc or leaving it does not. */
void Timeline::rename(const QString &step) {
    auto *button = m_buttons.value(step);
    const auto *one = find(step);
    if (!button || !one)
        return;
    auto *field = new QLineEdit(one->name, m_steps);
    field->setObjectName(QStringLiteral("renameStep"));
    field->setAccessibleName(tr("New name of %1").arg(one->name));
    field->setGeometry(button->geometry());
    field->selectAll();
    field->show();
    field->setFocus();
    connect(field, &QLineEdit::returnPressed, this, [this, field, step, old = one->name] {
        const auto name = field->text().trimmed();
        field->deleteLater();
        if (!name.isEmpty() && name != old)
            run(QStringLiteral("rename_feature"), {{u"feature"_s, step}, {u"name"_s, name}});
    });
    connect(field, &QLineEdit::editingFinished, field, &QObject::deleteLater);
}

QMenu *Timeline::menu(const QString &step) {
    const auto *one = find(step);
    auto *menu = new QMenu(this);
    menu->setObjectName(QStringLiteral("SCR-MODEL-02.E9"));
    if (!one)
        return menu;
    menu->addAction(tr("Edit"), this, [this, step] { edit(step); })->setObjectName(u"edit"_s);
    menu->addAction(tr("Rename"), this, [this, step] { rename(step); })->setObjectName(u"rename"_s);
    menu->addAction(one->suppressed ? tr("Switch on") : tr("Suppress"), this, [this, step] { suppress(step); })->setObjectName(u"suppress"_s);
    auto *when = menu->addAction(tr("Only when…"));
    when->setObjectName(u"onlyWhen"_s);
    when->setEnabled(false);
    when->setToolTip(tr("Not built yet: a condition for a step"));
    menu->setToolTipsVisible(true);
    menu->addAction(tr("Roll back to here"), this, [this, step] { rollBackTo(step); })->setObjectName(u"rollBack"_s);
    menu->addSeparator();
    menu->addAction(tr("Delete"), this, [this, step] { QTimer::singleShot(0, this, [this, step] { remove(step); }); })->setObjectName(u"delete"_s);
    return menu;
}

/** Where a dragged step or the bar would land, under the pointer: the insertion mark, red where the core refuses (I5). */
void Timeline::land(const QPoint &global) {
    const auto x = m_steps->mapFromGlobal(global).x();
    int landing = 0;
    for (const auto &id : m_order)
        if (const auto *button = m_buttons.value(id); button && button->geometry().center().x() < x)
            ++landing;
    const auto from = m_order.indexOf(m_dragged);
    const auto *part = shownPart();
    if (!part)
        return;
    m_refused = false;
    if (m_dragged == u"bar") {
        m_landingHint = landing == part->marker ? tr("The bar stays after %1").arg(landing ? part->steps[landing - 1].name : tr("the start"))
                                                : tr("Release to build up to %1").arg(landing ? part->steps[landing - 1].name : tr("the start"));
    } else if (landing == from || landing == from + 1) {
        m_landingHint = tr("%1 stays where it is").arg(part->steps[from].name);
    } else {
        QJsonArray ids;
        for (const auto &id : chosenWith(m_dragged))
            ids << id;
        QJsonObject args{{u"features"_s, ids}};
        if (landing < m_order.size())
            args.insert(u"before"_s, m_order[landing]);
        QString why;
        const auto answer = m_project.query(QStringLiteral("history_move"), QJsonDocument(args).toJson(QJsonDocument::Compact), &why);
        const auto said = answer ? QJsonDocument::fromJson(*answer).object() : QJsonObject{};
        m_refused = !said.value(u"allowed").toBool();
        m_landingHint = m_refused ? tr("It cannot go here: %1").arg(answer ? said.value(u"reason").toString() : why)
                                  : tr("Release to move %1 here").arg(part->steps[from].name);
    }
    m_landing = landing;
    // The mark: 3 px between the two buttons, in the colour of the selection, red where it is refused.
    const auto *after = landing < m_order.size() ? m_buttons.value(m_order[landing]) : nullptr;
    const auto *before = landing > 0 ? m_buttons.value(m_order[landing - 1]) : nullptr;
    const auto left = after ? after->geometry().left() - m_row->spacing() / 2 : before ? before->geometry().right() + m_row->spacing() / 2 : 0;
    auto colours = m_insert->palette();
    colours.setColor(QPalette::Window, m_refused ? wrongColour(palette()) : palette().color(QPalette::Highlight));
    m_insert->setPalette(colours);
    m_insert->setProperty("refused", m_refused);
    m_insert->setGeometry(left - scaled(1), scaled(2), scaled(3), m_steps->height() - scaled(4));
    m_insert->show();
    m_insert->raise();
    emit hintChanged();
}

/** Lets go of what was dragged: the bar rolls back, a step moves where the core allows it, and nothing happens elsewhere. */
void Timeline::drop() {
    const auto landing = m_landing;
    const auto dragged = m_dragged;
    const bool refused = m_refused;
    stopDragging();
    const auto *part = shownPart();
    if (!part || landing < 0)
        return;
    if (dragged == u"bar") {
        const auto after = landing > 0 ? m_order[landing - 1] : QString(); // the step that the bar now stands after
        const auto at = landing == 0 ? u"start"_s : landing == m_order.size() ? u"end"_s : after;
        if (landing != part->marker && run(QStringLiteral("roll_back"), {{u"part"_s, m_part}, {u"at"_s, at}}) && landing > 0)
            emit stepsChosen(m_part, {after}, true);
        return;
    }
    const auto from = m_order.indexOf(dragged);
    if (refused || from < 0 || landing == from || landing == from + 1)
        return;
    QJsonArray ids;
    for (const auto &id : chosenWith(dragged))
        ids << id;
    QJsonObject args{{u"features"_s, ids}};
    if (landing < m_order.size())
        args.insert(u"before"_s, m_order[landing]);
    run(QStringLiteral("move_steps"), args);
}

void Timeline::stopDragging() {
    const bool was = isDragging();
    m_dragged.clear();
    m_landing = -1;
    m_refused = false;
    m_insert->hide();
    if (was)
        emit hintChanged();
}

/** The keys of a step (A1): Left and Right go to the next step and choose it, Ctrl/Cmd with them moves it, Enter opens it, Space switches it off or on. */
bool Timeline::key(TimelineStep &button, const QKeyEvent &event) {
    const auto id = button.objectName().mid(int(qstrlen("step-")));
    const auto at = m_order.indexOf(id);
    const bool isMove = event.modifiers().testFlag(Qt::ControlModifier);
    switch (event.key()) {
    case Qt::Key_Return:
    case Qt::Key_Enter: edit(id); return true;
    case Qt::Key_Space: suppress(id); return true;
    case Qt::Key_Left:
    case Qt::Key_Right: {
        const auto to = at + (event.key() == Qt::Key_Left ? -1 : 1);
        if (to < 0 || to >= m_order.size())
            return true;
        if (isMove) {
            QJsonObject args{{u"features"_s, QJsonArray{id}}};
            const auto before = event.key() == Qt::Key_Left ? to : to + 1;
            if (before < m_order.size())
                args.insert(u"before"_s, m_order[before]);
            run(QStringLiteral("move_steps"), args);
            if (auto *again = m_buttons.value(id))
                again->setFocus();
        } else {
            const QString chosen = m_order[to];
            choose(chosen); // which rolls back and brings it into view (R-VIEW-017 C1); the buttons may be new then
            if (auto *again = m_buttons.value(chosen)) {
                again->show(); // the layout would show a new one only later, and a hidden button takes no focus
                again->setFocus();
            }
        }
        return true;
    }
    default: return false;
    }
}

bool Timeline::eventFilter(QObject *object, QEvent *event) {
    if (m_window.watches(object)) {
        if (event->type() == QEvent::Resize)
            fitRoom();
        return false;
    }
    auto *button = dynamic_cast<TimelineStep *>(object);
    if (!button && object != m_bar)
        return QWidget::eventFilter(object, event);
    const auto id = button ? button->objectName().mid(int(qstrlen("step-"))) : u"bar"_s;
    switch (event->type()) {
    case QEvent::MouseButtonPress:
        if (static_cast<QMouseEvent *>(event)->button() == Qt::LeftButton) {
            m_dragged = id;
            m_landing = -1;
            m_pressedAt = static_cast<QMouseEvent *>(event)->globalPosition().toPoint();
        }
        return object == m_bar;
    case QEvent::MouseMove: {
        const auto at = static_cast<QMouseEvent *>(event)->globalPosition().toPoint();
        if (m_dragged != id || (m_landing < 0 && (at - m_pressedAt).manhattanLength() < QApplication::startDragDistance()))
            return false;
        land(at);
        return true;
    }
    case QEvent::MouseButtonRelease:
        if (m_dragged == id && m_landing >= 0) {
            if (button)
                button->setDown(false);
            QTimer::singleShot(0, this, &Timeline::drop); // the button that was dragged may go with the change
            return true;
        }
        m_dragged.clear();
        return false;
    case QEvent::MouseButtonDblClick:
        if (button)
            edit(id);
        return button != nullptr;
    case QEvent::Enter:
        showHover(id == u"bar" ? QString() : id);
        m_hovered = button ? id : QString();
        emit stepHovered(m_hovered);
        return false;
    case QEvent::Leave:
        showHover({});
        if (std::exchange(m_hovered, {}) == id)
            emit stepHovered({});
        return false;
    case QEvent::KeyPress: return button && key(*button, *static_cast<QKeyEvent *>(event));
    case QEvent::ContextMenu: {
        if (!button)
            return false;
        std::unique_ptr<QMenu> shown(menu(id));
        shown->exec(static_cast<QContextMenuEvent *>(event)->globalPos());
        return true;
    }
    default: return false;
    }
}

void Timeline::setPictures(StepPictures *pictures) {
    if (m_pictures == pictures)
        return;
    if (m_pictures)
        disconnect(m_pictures, nullptr, this, nullptr);
    m_pictures = pictures;
    m_pictureToggle->setText(pictures ? tr("Hide step pictures") : tr("Show step pictures"));
    m_pictureToggle->setToolTip(pictures ? tr("Show only the names of the steps") : tr("Show a picture of the part after each step"));
    if (pictures) {
        connect(pictures, &StepPictures::pictureChanged, this, &Timeline::showPicture);
        connect(pictures, &StepPictures::shapesChanged, this, &Timeline::showPictures);
    }
    for (auto *button : std::as_const(m_buttons))
        button->setShowsPicture(picturesOn());
    showPictures();
    fitHeight();
    if (picturesOn())
        QTimer::singleShot(0, this, [this] {
            if (picturesOn())
                m_pictures->setFirst(visibleSteps());
        });
}

void Timeline::showEvent(QShowEvent *event) {
    QWidget::showEvent(event);
    m_window.follow(this);
    fitRoom();
    keepBarInView();
}

void Timeline::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    keepBarInView(); // a narrower bar may hide it
}

/** In a low window the pictures give their room to the view, and the bar shows names and values only. */
void Timeline::fitRoom() {
    const bool roomy = window() == this || window()->height() >= scaled(LOW_WINDOW);
    m_pictureToggle->setVisible(roomy);
    if (roomy == std::exchange(m_roomy, roomy))
        return;
    for (auto *button : std::as_const(m_buttons))
        button->setShowsPicture(picturesOn());
    showPictures();
    fitHeight();
    keepBarInView();
}

void Timeline::showPictures() {
    for (const auto &id : std::as_const(m_order))
        showPicture(id);
}

void Timeline::showPicture(const QString &step) {
    auto *button = m_buttons.value(step);
    if (!button || !m_pictures)
        return;
    const auto picture = m_pictures->picture(step);
    button->setPicture(picture.image, picture.pending);
}

/** As high as a step: with pictures, the picture and the name under it. */
void Timeline::fitHeight() {
    const auto *part = shownPart();
    if (!picturesOn() || !part || part->steps.isEmpty()) {
        setFixedHeight(scaled(36));
        return;
    }
    TimelineStep probe(u"Step"_s, {});
    probe.setFont(font());
    probe.setShowsPicture(true);
    setFixedHeight(std::max(scaled(36), probe.sizeHint().height() + scaled(6)));
}

QString Timeline::chosenStep() const {
    QString chosen;
    for (const auto &id : m_order)
        if (m_selection.contains(bodyOf(id)))
            chosen = id;
    return chosen.isEmpty() ? m_open : chosen;
}

/** Gives buttons just made their place, and the row of them its width in the scroll area, which both wait for an event otherwise. */
void Timeline::settle() const {
    QCoreApplication::sendPostedEvents(m_steps, QEvent::LayoutRequest);
}

QStringList Timeline::visibleSteps() const {
    settle();
    QStringList seen;
    const QRect shown(m_steps->mapFrom(m_view->viewport(), QPoint()), m_view->viewport()->size());
    for (const auto &id : m_order)
        if (const auto *button = m_buttons.value(id); button && shown.intersects(button->geometry()))
            seen << id;
    return seen;
}

QWidget *Timeline::button(const QString &step) const { return m_buttons.value(step); }

QString Timeline::placeOf(const QString &step) const {
    const auto *part = shownPart();
    const auto *one = find(step);
    if (!part || !one)
        return {};
    const auto at = std::ranges::find(part->steps, step, &HistoryStep::id) - part->steps.begin();
    return tr("Step %1 of %2 · %3").arg(at + 1).arg(part->steps.size()).arg(one->name);
}

QString Timeline::valueOf(const QString &step) const {
    const auto *one = find(step);
    if (!one || one->field.isEmpty())
        return {};
    return one->field + u' ' + m_project.show(one->mm).text;
}
