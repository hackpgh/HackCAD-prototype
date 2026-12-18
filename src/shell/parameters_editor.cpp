#include "parameters_editor.h"

#include "interface_scale.h"
#include "name_list.h"
#include "project.h"
#include "screen_part.h"
#include "sketch_command.h"
#include "value_field.h"

#include <QApplication>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonObject>
#include <QKeyEvent>
#include <QLineEdit>
#include <QScopedValueRollback>
#include <QTimer>

#include <algorithm>
#include <functional>
#include <utility>

/** Holds the fields of a row. What happens over it is not for the list below it. */
class ParametersEditor::Box : public QWidget {
public:
    Box(QWidget *over, std::function<bool(bool)> tab, std::function<void()> fit) : QWidget(over), m_tab(std::move(tab)), m_fit(std::move(fit)) {
        setObjectName(QStringLiteral("rowFields"));
        setAttribute(Qt::WA_NoMousePropagation);
        setAutoFillBackground(true);
        setBackgroundRole(QPalette::Base);
    }

protected:
    bool event(QEvent *event) override {
        const bool taken = QWidget::event(event);
        if (event->type() == QEvent::LayoutRequest)
            m_fit(); // a field grew by what it says
        return taken;
    }
    void keyPressEvent(QKeyEvent *event) override { event->accept(); }
    bool focusNextPrevChild(bool next) override { return m_tab(next); }

private:
    std::function<bool(bool)> m_tab;
    std::function<void()> m_fit;
};

ParametersEditor::ParametersEditor(Project &project, ParametersTree &tree) : QObject(&tree), m_project(project), m_tree(tree) {
    connect(&tree, &ParametersTree::laidOut, this, &ParametersEditor::place);
    connect(&project, &Project::opened, this, &ParametersEditor::forget);
    connect(qApp, &QApplication::focusChanged, this, [this](const QWidget *old, const QWidget *now) {
        if (m_box && !m_busy && old && m_box->isAncestorOf(old) && now && now->window() == m_tree.window() && !m_box->isAncestorOf(now))
            left();
    });
}

/** Ends what is being typed, so that another row can be opened; false when it cannot be used, and then its fields get the focus. */
bool ParametersEditor::ready() {
    if (!m_box)
        return true;
    if (isEmpty() || finish(false)) {
        if (m_box)
            end();
        return true;
    }
    resume();
    emit said(tr("Finish this row first: correct it, or press Esc to leave it"), true);
    return false;
}

const ParameterShown *ParametersEditor::readyFor(const QString &parameter) {
    if (!ready())
        return nullptr;
    const auto *one = m_tree.parameter(parameter);
    if (one)
        m_tree.choose(parameter);
    return one;
}

void ParametersEditor::begin(Doing doing) {
    m_doing = doing;
    m_box = new Box(m_tree.viewport(), [this](bool next) { return tab(next); }, [this] { place(); });
    emit said({}, false);
    if (doing != Doing::adding && m_tree.emptyRow())
        m_tree.keepEmptyRow({});
}

/** Takes the fields away. Nothing of them is used any more. */
void ParametersEditor::end() {
    if (!m_box)
        return;
    const QScopedValueRollback busy(m_busy, true);
    if (m_value)
        m_value->blockSignals(true);
    hide();
    std::exchange(m_box, nullptr)->deleteLater();
    m_name = nullptr;
    m_value = nullptr;
    settle();
}

/** Gives the rows their own heights again: not while a button is held, or a click on another row would hit the one beside it. */
void ParametersEditor::settle() {
    if (m_box)
        return;
    if (QGuiApplication::mouseButtons() != Qt::NoButton) {
        constexpr int SOON = 30;
        QTimer::singleShot(SOON, this, &ParametersEditor::settle);
        return;
    }
    m_tree.keepHeight(nullptr, 0);
    m_tree.keepEmptyRow({});
    m_tree.keepGroups(m_groups);
    emit resized();
}

/** Esc: all is as it was. */
void ParametersEditor::cancel() {
    const auto chosen = m_doing == Doing::adding ? m_last : m_parameter;
    if (m_doing == Doing::newGroup)
        m_groups.removeOne(m_place);
    const auto group = m_place;
    const bool named = m_doing == Doing::group;
    end();
    if (named)
        m_tree.choose(group);
    else if (!chosen.isEmpty())
        m_tree.choose(chosen);
    emit said({}, false);
}

void ParametersEditor::forget() {
    m_groups.clear();
    m_last.clear();
    end();
}

void ParametersEditor::makeName(const QString &text, const QString &spoken) {
    m_name = new QLineEdit(text, m_box);
    nameScreenPart(*m_name, QLatin1StringView("SCR-PARAM-01.E2"), spoken);
    m_name->installEventFilter(this);
    m_name->show();
}

void ParametersEditor::makeValue() {
    const auto *one = m_tree.parameter(m_parameter);
    // A value without a unit may get one: "42" becomes "42 mm".
    const bool keeps = one && (one->kind == QLatin1StringView("length") || one->kind == QLatin1StringView("angle"));
    m_value = new ValueField(m_project, keeps ? one->kind : QString(), m_box);
    m_value->setOwner(one ? one->id : m_place.scope == PROJECT_SCOPE ? QString() : m_place.scope);
    m_value->setLabel(one ? one->name : tr("Value of the new parameter"));
    if (one)
        m_value->setFormula(one->text);
    m_value->line()->installEventFilter(this); // before the filter of the field
    connect(m_value, &ValueField::entered, this, &ParametersEditor::valueEntered);
    if (one)
        connect(m_value, &ValueField::formulaChanged, this, [this](const QString &formula) {
            if (const auto why = useValue(formula); !why.isEmpty() && m_value)
                m_value->refuse(why);
        });
    m_value->show();
}

void ParametersEditor::add(const ParameterPlace &place) {
    if (!ready())
        return;
    emit allWanted();
    begin(Doing::adding);
    m_place = place;
    m_parameter.clear();
    m_last.clear();
    makeName({}, tr("Name of the new parameter"));
    makeValue();
    m_tree.keepEmptyRow(place);
    showRow();
    m_name->setFocus();
}

void ParametersEditor::editValue(const QString &parameter) {
    if (m_box && m_doing == Doing::value && m_parameter == parameter) {
        resume();
        return;
    }
    const auto *one = readyFor(parameter);
    if (!one)
        return;
    if (ParametersTree::isSwitch(*one)) {
        m_tree.setFocus();
        return;
    }
    begin(Doing::value);
    m_parameter = parameter;
    makeValue();
    showRow();
    m_value->setFocus();
    m_value->line()->selectAll();
}

void ParametersEditor::rename(const QString &parameter) {
    const auto *one = readyFor(parameter);
    if (!one)
        return;
    begin(Doing::name);
    m_parameter = parameter;
    makeName(one->name, tr("New name of %1").arg(one->name));
    showRow();
    m_name->setFocus();
    m_name->selectAll();
}

void ParametersEditor::rename(const ParameterPlace &group) {
    if (!ready())
        return;
    m_tree.choose(group);
    begin(Doing::group);
    m_place = group;
    makeName(group.group, tr("New name of the group %1").arg(group.group));
    showRow();
    m_name->setFocus();
    m_name->selectAll();
}

void ParametersEditor::addGroup(const QString &scope, const QStringList &parameters) {
    if (!ready())
        return;
    emit allWanted();
    const auto there = m_tree.groupsIn(scope);
    const auto first = tr("New group");
    auto name = first;
    for (int i = 2; there.contains(name); ++i)
        name = QStringLiteral("%1 %2").arg(first).arg(i);
    begin(Doing::newGroup);
    m_place = {scope, name};
    m_members = parameters;
    m_groups << m_place;
    makeName(name, tr("Name of the new group"));
    m_tree.keepGroups(m_groups);
    showRow();
    m_name->setFocus();
    m_name->selectAll();
}

void ParametersEditor::removeGroup(const ParameterPlace &group) {
    if (!ready())
        return;
    QStringList members;
    for (const auto &one : m_tree.parameters())
        if (one.scope == group.scope && one.group == group.group && !one.exposed)
            members << one.id;
    m_groups.removeOne(group);
    m_tree.keepGroups(m_groups);
    if (!members.isEmpty() && execute(QStringLiteral("arrange_parameters"),
                                      {{QStringLiteral("parameters"), QJsonArray::fromStringList(members)}, {QStringLiteral("group"), QString()}}))
        m_tree.choose(members.first());
}

bool ParametersEditor::resume() {
    if (!m_box)
        return false;
    emit allWanted();
    showRow();
    QWidget *field = m_value ? static_cast<QWidget *>(m_value) : m_name;
    if (m_name && (m_name->text().trimmed().isEmpty() || !m_value))
        field = m_name;
    field->setFocus();
    return true;
}

QTreeWidgetItem *ParametersEditor::row() const {
    switch (m_doing) {
    case Doing::adding: return m_tree.emptyRow();
    case Doing::value:
    case Doing::name: return m_tree.rowOf(m_parameter);
    default: return m_tree.rowOf(m_place);
    }
}

/** Brings the row with the fields in sight. */
void ParametersEditor::showRow() {
    place();
    if (auto *item = row())
        m_tree.scrollToItem(item);
    place();
}

/** Hides the fields. The list gets their focus: Qt would look for the next one as if Tab had been pressed. */
void ParametersEditor::hide() {
    const QScopedValueRollback busy(m_busy, true);
    if (m_box->isAncestorOf(QApplication::focusWidget()))
        m_tree.setFocus();
    m_box->hide();
}

/** Puts the fields over the cells of their row, which is as high as they are. */
void ParametersEditor::place() {
    if (!m_box || m_placing)
        return;
    const QScopedValueRollback placing(m_placing, true);
    auto *item = row();
    if (!item) { // somebody else deleted it
        const auto typed = m_name ? m_name->text() : m_value->line()->text();
        const bool edited = m_name ? m_name->isModified() : m_value->isEdited();
        QMetaObject::invokeMethod(this, [this, typed, edited] {
            if (!m_box)
                return;
            end();
            emit said(edited ? tr("The row is gone. You were typing: %1").arg(typed) : tr("The row is gone"), true);
        }, Qt::QueuedConnection);
        if (m_value)
            m_value->blockSignals(true); // there is nothing that could take what it has
        hide();
        return;
    }
    const auto *header = m_tree.header();
    const int left = m_tree.columnViewportPosition(ParametersTree::VALUE);
    const int right = m_tree.columnViewportPosition(ParametersTree::RESULT) + header->sectionSize(ParametersTree::RESULT);
    const int gap = scaled(2);
    int height = m_name ? m_name->sizeHint().height() : 0;
    if (m_value) {
        const int width = std::max(1, right - left - gap);
        const int wanted = m_value->hasHeightForWidth() ? m_value->heightForWidth(width) : m_value->sizeHint().height();
        height = std::max(height, wanted);
    }
    const QSize hint(0, height + 2 * gap);
    if (item->sizeHint(ParametersTree::VALUE) != hint) {
        m_tree.keepHeight(item, hint.height());
        QMetaObject::invokeMethod(this, [this] {
            if (auto *grown = m_box ? row() : nullptr)
                m_tree.scrollToItem(grown); // what grew may reach below the list
            emit resized();
        }, Qt::QueuedConnection);
    }
    auto where = m_tree.visualItemRect(item);
    if (item->isHidden() || !where.isValid()) {
        hide();
        return;
    }
    const int name = m_tree.visualRect(m_tree.model()->index(0, 0)).x(); // some styles indent the first column
    const int from = m_name ? std::max({where.x(), name, m_tree.columnViewportPosition(ParametersTree::NAME)}) : left;
    const int to = m_value ? right : m_doing == Doing::name ? left : right;
    m_box->setGeometry(from, where.y(), std::max(1, to - from), where.height());
    if (m_name)
        m_name->setGeometry(0, gap, (m_value ? left - from : to - from) - gap, m_name->sizeHint().height());
    if (m_value)
        m_value->setGeometry(left - from, gap, right - left - gap, where.height() - 2 * gap);
    m_box->show();
    m_box->raise();
}

bool ParametersEditor::isEmpty() const {
    return m_doing == Doing::adding && m_name->text().trimmed().isEmpty() && m_value->line()->text().trimmed().isEmpty();
}

/** Whether a new parameter has a name and a value. */
bool ParametersEditor::isComplete() const {
    return !m_name->text().trimmed().isEmpty() && !m_value->isEdited() && !bare(m_value->formula()).isEmpty();
}

/** Runs a command and says why it was refused. */
bool ParametersEditor::execute(const QString &type, const QJsonObject &arguments) {
    const bool done = m_project.execute(commandText(type, arguments, {}));
    emit said(done ? QString() : m_project.problem(), !done);
    return done;
}

/** Puts what was typed to use; false when it cannot be, and then it stays. */
bool ParametersEditor::finish(bool asks) {
    if (!m_value)
        return commitName();
    const QPointer<QWidget> box(m_box);
    const bool good = m_value->enter(asks);
    if (!box || m_box != box)
        return true;
    return good && (m_doing != Doing::adding || commitNew());
}

bool ParametersEditor::commitNew() {
    if (!isComplete()) {
        (m_name->text().trimmed().isEmpty() ? static_cast<QWidget *>(m_name) : m_value)->setFocus();
        emit said(m_name->text().trimmed().isEmpty() ? tr("Give the value a name, like wall") : tr("Give %1 a value, like 2 or wall * 2").arg(m_name->text().trimmed()), true);
        return false;
    }
    QJsonObject arguments{{QStringLiteral("name"), m_name->text().trimmed()}, {QStringLiteral("formula"), m_value->formula()}};
    if (!m_place.group.isEmpty())
        arguments[QStringLiteral("group")] = m_place.group;
    if (m_place.scope != PROJECT_SCOPE)
        arguments[QStringLiteral("part")] = m_place.scope;
    if (!m_value->create().isEmpty())
        arguments[QStringLiteral("create")] = createArgument(m_value->create());
    const auto name = m_name->text().trimmed();
    const QScopedValueRollback busy(m_busy, true);
    if (!execute(QStringLiteral("add_parameter"), arguments)) {
        m_name->setFocus();
        m_name->selectAll();
        return false;
    }
    for (const auto &one : m_tree.parameters())
        if (one.name == name && one.scope == m_place.scope)
            m_last = one.id;
    m_name->clear();
    m_value->setFormula({});
    return true;
}

/** Gives a parameter or a group the name in the field. */
bool ParametersEditor::commitName() {
    const auto name = m_name->text().trimmed();
    if (m_doing == Doing::name) {
        const auto *one = m_tree.parameter(m_parameter);
        const QScopedValueRollback busy(m_busy, true);
        return !one || one->name == name ||
               execute(QStringLiteral("rename_parameter"), {{QStringLiteral("parameter"), m_parameter}, {QStringLiteral("name"), name}});
    }
    if (m_doing == Doing::group && name == m_place.group)
        return true;
    const bool taken = name != m_place.group && m_tree.groupsIn(m_place.scope).contains(name);
    if (name.isEmpty() || taken) {
        emit said(taken ? tr("There is a group %1 already. Choose another name").arg(name) : tr("Type a name for the group"), true);
        return false;
    }
    auto members = m_members;
    if (m_doing == Doing::group) {
        members.clear();
        for (const auto &one : m_tree.parameters())
            if (one.scope == m_place.scope && one.group == m_place.group && !one.exposed)
                members << one.id;
    }
    const QScopedValueRollback busy(m_busy, true);
    const ParameterPlace place{m_place.scope, name};
    if (!members.isEmpty() && !execute(QStringLiteral("arrange_parameters"),
                                       {{QStringLiteral("parameters"), QJsonArray::fromStringList(members)}, {QStringLiteral("group"), name}}))
        return false;
    m_groups.removeOne(m_place);
    if (members.isEmpty())
        m_groups << place;
    m_place = place;
    m_tree.keepGroups(m_groups);
    return true;
}

/** Gives the parameter another formula; the reason when the project does not take it. */
QString ParametersEditor::useValue(const QString &formula) {
    const auto *one = m_tree.parameter(m_parameter);
    if (!one)
        return {};
    QJsonObject arguments{{QStringLiteral("parameter"), m_parameter}, {QStringLiteral("formula"), formula}};
    const auto kind = readFormula(m_project, formula, {}, m_parameter, m_value->create()).kind;
    if (!kind.isEmpty() && kind != one->kind && (one->kind == QLatin1StringView("number") || one->kind == QLatin1StringView("yes_no")))
        arguments[QStringLiteral("kind")] = kind;
    if (!m_value->create().isEmpty())
        arguments[QStringLiteral("create")] = createArgument(m_value->create());
    const bool done = m_project.execute(commandText(QStringLiteral("edit_parameter"), arguments, {}));
    return done ? QString() : m_project.problem();
}

/** Enter in a name. */
void ParametersEditor::nameEntered() {
    if (m_doing != Doing::adding) {
        if (!commitName())
            return;
        const bool opens = m_doing == Doing::newGroup && m_members.isEmpty();
        const bool isGroup = m_doing != Doing::name;
        const auto place = m_place;
        const auto parameter = m_parameter;
        end();
        m_tree.setFocus(); // a group with another name is another row, which took the focus from the field
        if (opens)
            return add(place);
        if (isGroup)
            m_tree.choose(place);
        else
            m_tree.choose(parameter);
        return;
    }
    const auto name = m_name->text().trimmed();
    if (name.isEmpty() && m_value->line()->text().trimmed().isEmpty())
        return cancel();
    if (!name.isEmpty()) { // what is wrong with it is said before the value is typed
        const auto read = readFormula(m_project, QStringLiteral("1"), {}, m_place.scope == PROJECT_SCOPE ? QString() : m_place.scope, {{name, QStringLiteral("1"), {}}});
        emit said(read.reason, true);
        if (!read.reason.isEmpty())
            return m_name->selectAll();
    }
    if (isComplete())
        valueEntered();
    else
        m_value->setFocus();
}

/** Enter in a value that is in use now. */
void ParametersEditor::valueEntered() {
    if (m_doing == Doing::adding) {
        if (isEmpty())
            return cancel();
        if (!commitNew())
            return;
        showRow();
        m_name->setFocus();
        return;
    }
    const auto parameter = m_parameter;
    end();
    m_tree.choose(parameter);
}

/** Tab in a field: to the next one, or on to the next row. */
bool ParametersEditor::tab(bool next) {
    const bool inName = m_name && m_name->hasFocus();
    if (m_doing == Doing::adding) {
        if (inName && next) {
            m_value->setFocus();
            m_value->line()->selectAll();
        } else if (inName) {
            m_tree.setFocus(); // what is there is used, or stays
        } else if (!next) {
            m_name->setFocus();
            m_name->selectAll();
        } else if (isEmpty()) {
            cancel();
        } else if (finish(false) && m_box) {
            showRow();
            m_name->setFocus();
        }
        return true;
    }
    if (m_doing != Doing::value) {
        nameEntered();
        return true;
    }
    if (!finish(false))
        return true;
    const auto parameter = m_parameter, other = m_tree.neighbour(parameter, next);
    end();
    m_tree.choose(parameter);
    if (!other.isEmpty())
        editValue(other);
    return true;
}

/** The focus went to something else in the window. What is complete is used; the rest stays in its row. */
void ParametersEditor::left() {
    if (m_doing == Doing::adding ? isEmpty() || (isComplete() && commitNew()) : m_value ? !m_value->isEdited() : commitName())
        end();
}

bool ParametersEditor::eventFilter(QObject *object, QEvent *event) {
    const bool overrides = event->type() == QEvent::ShortcutOverride;
    if (!m_box || (!overrides && event->type() != QEvent::KeyPress))
        return QObject::eventFilter(object, event);
    const int key = static_cast<QKeyEvent *>(event)->key();
    const bool enters = object == m_name && (key == Qt::Key_Return || key == Qt::Key_Enter);
    const auto *names = m_value ? m_value->findChild<NameList *>() : nullptr;
    const bool leaves = key == Qt::Key_Escape && !(names && names->isVisible());
    if (!enters && !leaves)
        return QObject::eventFilter(object, event);
    event->accept();
    if (overrides)
        return true;
    if (enters)
        nameEntered();
    else
        cancel();
    return true;
}
