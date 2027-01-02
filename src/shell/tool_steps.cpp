#include "tool_steps.h"

#include "tool_register.h"
#include "value_field.h"
#include "workspace_mode.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QApplication>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QLineEdit>
#include <QSpinBox>
#include <QTimer>

#include <algorithm>
#include <functional>
#include <optional>
#include <utility>

StepTracker::StepTracker(const ToolRegister &tools, const WorkspaceModes &modes, QWidget &properties, std::function<void()> touched,
                         QObject *parent)
    : QObject(parent), m_tools(tools), m_modes(modes), m_properties(properties), m_touched(std::move(touched)) {}

int StepTracker::current() const {
    const auto open = std::ranges::find_if(m_states, [](const State &state) { return !state.isDone; });
    return open == m_states.end() ? -1 : int(open - m_states.begin());
}

bool StepTracker::waitsForPick() const { return m_waitsForPick; }

/** The row with this name that shows, as several panels may have one. */
QWidget *StepTracker::rowOf(const QString &name) {
    auto &known = m_rows[name];
    if (!known || known->objectName() != name || !known->isVisibleTo(&m_properties)) {
        const auto found = m_properties.findChildren<QWidget *>(name);
        for (QWidget *shownBy : found) // the line around a field is what a tool hides; a filter is there once, however often it is asked
            for (; shownBy && shownBy != &m_properties; shownBy = shownBy->parentWidget())
                shownBy->installEventFilter(this);
        const auto shown = std::ranges::find_if(found, [this](const QWidget *row) { return row->isVisibleTo(&m_properties); });
        known = shown == found.end() ? nullptr : *shown;
    }
    if (known)
        watch(*known); // each time, as a panel may have built some of its controls again
    return known;
}

void StepTracker::watch(QWidget &row) {
    listen(row);
    for (auto *control : row.findChildren<QWidget *>())
        listen(*control);
}

void StepTracker::listen(QWidget &control) {
    if (m_watched.contains(&control))
        return;
    m_watched << &control;
    connect(&control, &QObject::destroyed, this, [this](const QObject *gone) { m_watched.remove(gone); });
    const auto set = [this, &control] { touch(control); };
    if (auto *line = qobject_cast<QLineEdit *>(&control)) {
        connect(line, &QLineEdit::textEdited, this, set);
        // A handle that is dragged, or a size typed beside it in the view, writes into the field of the panel.
        connect(line, &QLineEdit::textChanged, this, [this, &control] {
            const auto *typing = QApplication::focusWidget();
            const bool isInView = qobject_cast<const QLineEdit *>(typing) && !m_properties.isAncestorOf(typing);
            if (QApplication::mouseButtons().testFlag(Qt::LeftButton) || isInView)
                touch(control);
        });
    } else if (auto *list = qobject_cast<QComboBox *>(&control)) {
        connect(list, &QComboBox::activated, this, set);
    } else if (auto *spin = qobject_cast<QSpinBox *>(&control)) {
        connect(spin, &QSpinBox::valueChanged, this, [this, spin] { spin->hasFocus() ? touch(*spin) : void(); }); // the arrow keys
    } else if (auto *number = qobject_cast<QDoubleSpinBox *>(&control)) {
        connect(number, &QDoubleSpinBox::valueChanged, this, [this, number] { number->hasFocus() ? touch(*number) : void(); });
    } else if (auto *button = qobject_cast<QAbstractButton *>(&control)) {
        connect(button, &QAbstractButton::clicked, this, set);
    } else if (auto *view = qobject_cast<QAbstractItemView *>(&control)) {
        connect(view, &QAbstractItemView::clicked, this, set);
    }
}

void StepTracker::touch(const QWidget &control) {
    if (m_tool.isEmpty())
        return;
    for (const QWidget *widget = &control; widget && widget != &m_properties; widget = widget->parentWidget())
        if (!widget->objectName().isEmpty())
            m_set << widget->objectName();
    tell();
}

/** A step comes and goes with its fields, also when the tool itself shows or hides them. */
bool StepTracker::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() == QEvent::ShowToParent || event->type() == QEvent::HideToParent)
        tell();
    return QObject::eventFilter(watched, event);
}

void StepTracker::tell() {
    if (!std::exchange(m_isTold, true)) // later, as the field and the mode may not have read the value yet
        QTimer::singleShot(0, this, [this] {
            m_isTold = false;
            m_touched();
        });
}

std::optional<bool> StepTracker::pickOf(const QString &what) const {
    for (const auto *mode : m_modes.all())
        if (const auto answer = mode->hasPicked(what))
            return answer;
    return {};
}

bool StepTracker::isSet(const GuideStep &step) {
    if (!step.pick.isEmpty())
        if (const auto answer = pickOf(step.pick))
            return *answer;
    bool any = false;
    for (const auto &name : step.rows) {
        any = any || m_set.contains(name);
        auto *row = rowOf(name);
        if (!row)
            continue;
        const auto fields = row->findChildren<ValueField *>();
        if (std::ranges::any_of(fields, [&](const ValueField *field) {
                return field->isVisibleTo(&m_properties) && (field->formula().trimmed().isEmpty() || !field->problem().isEmpty());
            }))
            return false;
    }
    return any;
}

void StepTracker::refresh() {
    if (m_tool != m_tools.active()) {
        m_tool = m_tools.active();
        m_guide = guideOf(m_tool);
        m_set.clear();
        m_rows.clear();
    }
    m_states.clear();
    m_waitsForPick = false;
    bool isOpen = false, picks = false; // whether an open step, and an open pick, came before
    for (const auto &step : std::as_const(m_guide.steps)) {
        const bool isDone = isSet(step);
        const bool isHidden = !step.rows.isEmpty() && std::ranges::none_of(step.rows, [this](const QString &row) { return rowOf(row) != nullptr; });
        if (isHidden && !picks)
            continue; // what was chosen needs no such field; before the picks are made, a tool may show none yet
        picks = picks || (!step.pick.isEmpty() && !isDone);
        m_waitsForPick = m_waitsForPick || (!isOpen && !isDone && !step.pick.isEmpty());
        isOpen = isOpen || !isDone;
        m_states << State{step.text, isDone};
    }
}
