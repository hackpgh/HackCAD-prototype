#include "shape_panel.h"

#include "interface_scale.h"
#include "parameters.h"
#include "screen_part.h"
#include "theme.h"
#include "value_field.h"

#include <QAbstractItemView>
#include <QButtonGroup>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QToolButton>
#include <QVBoxLayout>

#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;

/** A row of a field and what stands beside it. */
QWidget *rowOf(QWidget *field, QWidget *beside = nullptr) {
    auto *row = new QWidget;
    auto *layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 6);
    layout->addWidget(field, 1);
    if (beside)
        layout->addWidget(beside, 0, Qt::AlignTop);
    return row;
}

/** A small cross that takes away what a row picked. */
QToolButton *crossOf(const QString &words) {
    auto *cross = new QToolButton;
    cross->setText(u"✕"_s);
    cross->setAutoRaise(true);
    cross->setToolTip(words);
    cross->setAccessibleName(words);
    return cross;
}

/** The name of the operation in a command, as for Extrude (SCR-MODEL-05 E6). */
const char *const OPERATIONS[] = {"new_body", "join", "cut", "intersect"};

} // namespace

ShapePanel::ShapePanel(Kind kind, Project &project, QWidget *parent)
    : QWidget(parent), m_kind(kind), m_profile(new QLabel), m_axis(new QLabel), m_path(new QLabel), m_problem(new QLabel),
      m_list(new QListWidget), m_angle(new QDoubleSpinBox), m_follow(new QRadioButton(tr("Follow the path"))),
      m_upright(new QRadioButton(tr("Keep upright"))), m_diameter(new ValueField(project, u"length"_s)), m_diameterRow(nullptr),
      m_operation(new QComboBox), m_fields(new QWidget) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 8);
    auto *form = new QFormLayout(m_fields);
    form->setContentsMargins(0, 0, 0, 0);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    const auto add = [&](const QString &label, QWidget *field, QWidget *row, QLatin1StringView clause) {
        nameScreenPart(*row, clause, label);
        m_parts.append({row, clause});
        auto *name = new QLabel(label);
        name->setBuddy(field);
        form->addRow(name, row);
        return row;
    };

    // E1: the profile; for a loft a list in the order it goes through them (A1).
    if (kind == Kind::Loft) {
        m_list->setAccessibleName(tr("Profiles, in order"));
        m_list->setToolTip(tr("The loft goes through them in this order. Alt+Up and Alt+Down move the chosen one"));
        m_list->setMaximumHeight(scaled(110));
        m_list->installEventFilter(this);
        auto *clear = crossOf(tr("Pick nothing"));
        add(tr("Profiles"), m_list, rowOf(m_list, clear), QLatin1StringView("SCR-MODEL-13.E1"));
        connect(clear, &QToolButton::clicked, this, &ShapePanel::clearWanted);
    } else {
        m_profile->setAccessibleName(tr("Profile"));
        auto *clear = crossOf(tr("Pick nothing"));
        add(tr("Profile"), clear, rowOf(m_profile, clear), QLatin1StringView("SCR-MODEL-13.E1"));
        connect(clear, &QToolButton::clicked, this, &ShapePanel::clearWanted);
    }

    if (kind == Kind::Revolve) {
        // E2 and E3: the axis, and how far it turns.
        m_axis->setAccessibleName(tr("Axis"));
        add(tr("Axis"), m_axis, rowOf(m_axis), QLatin1StringView("SCR-MODEL-13.E2"));
        m_angle->setRange(0.01, 360);
        m_angle->setDecimals(2);
        m_angle->setSuffix(u"°"_s);
        m_angle->setAccessibleName(tr("Angle in degrees"));
        m_angle->setToolTip(tr("360° makes a whole turn"));
        add(tr("Angle"), m_angle, rowOf(m_angle), QLatin1StringView("SCR-MODEL-13.E3"));
        m_angle->installEventFilter(this);
        connect(m_angle, &QDoubleSpinBox::valueChanged, this, &ShapePanel::edited);
    }

    if (kind == Kind::Sweep) {
        // E4, E5 and E7: the path, how the profile goes along it, and a round profile when none is picked.
        m_path->setAccessibleName(tr("Path"));
        auto *clear = crossOf(tr("Pick no path"));
        add(tr("Path"), clear, rowOf(m_path, clear), QLatin1StringView("SCR-MODEL-13.E4"));
        connect(clear, &QToolButton::clicked, this, &ShapePanel::clearPathWanted);
        // As in the mockup, its words stand above the two choices over the whole width, which leaves the fields their room.
        auto *ways = new QWidget;
        auto *wayRow = new QVBoxLayout(ways);
        wayRow->setContentsMargins(0, 0, 0, 0);
        auto *title = new QLabel(tr("Profile along the path"));
        title->setBuddy(m_follow);
        wayRow->addWidget(title);
        wayRow->addWidget(m_follow);
        wayRow->addWidget(m_upright);
        m_follow->setToolTip(tr("The profile turns with the path, as a pipe does"));
        m_upright->setToolTip(tr("The profile keeps its direction, as a rail on a stair does"));
        auto *group = new QButtonGroup(this);
        group->addButton(m_follow);
        group->addButton(m_upright);
        nameScreenPart(*ways, QLatin1StringView("SCR-MODEL-13.E5"), tr("Profile along the path"));
        m_parts.append({ways, QLatin1StringView("SCR-MODEL-13.E5")});
        form->addRow(ways);
        connect(m_upright, &QRadioButton::toggled, this, &ShapePanel::edited);
        m_diameter->setLabel(tr("diameter"));
        m_diameter->line()->setAccessibleName(tr("Circle diameter"));
        m_diameter->setToolTip(tr("A round profile, when no region is picked"));
        m_diameterRow = add(tr("Circle Ø"), m_diameter->line(), rowOf(m_diameter), QLatin1StringView("SCR-MODEL-13.E7"));
        connect(m_diameter, &ValueField::entered, this, &ShapePanel::accepted);
        connect(m_diameter->line(), &QLineEdit::textEdited, this, &ShapePanel::edited);
    }

    // E9: what it does to the body it touches.
    m_operation->addItem(tr("New body"), QString::fromLatin1(OPERATIONS[0]));
    m_operation->addItem(tr("Join"), QString::fromLatin1(OPERATIONS[1]));
    m_operation->addItem(tr("Cut"), QString::fromLatin1(OPERATIONS[2]));
    m_operation->addItem(tr("Intersect"), QString::fromLatin1(OPERATIONS[3]));
    m_operation->setAccessibleName(tr("Operation"));
    m_operation->installEventFilter(this);
    add(tr("Operation"), m_operation, rowOf(m_operation), QLatin1StringView("SCR-MODEL-13.E9"));
    connect(m_operation, &QComboBox::currentIndexChanged, this, &ShapePanel::edited);
    m_problem->setWordWrap(true);
    m_problem->setObjectName(u"shapeProblem"_s);
    form->addRow(m_problem);

    // The fields scroll when the window is low; OK and Cancel stay at the bottom.
    auto *scroll = new QScrollArea;
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *holder = new QWidget;
    auto *held = new QVBoxLayout(holder);
    held->setContentsMargins(0, 0, 0, 0);
    held->addWidget(m_fields);
    held->addStretch(1);
    scroll->setWidget(holder);
    layout->addWidget(scroll, 1);
    auto *buttons = new QWidget;
    auto *row = new QHBoxLayout(buttons);
    row->setContentsMargins(0, 0, 0, 0);
    row->addStretch(1);
    auto *cancel = new QPushButton(tr("Cancel"));
    auto *ok = new QPushButton(tr("OK"));
    ok->setDefault(true);
    row->addWidget(cancel);
    row->addWidget(ok);
    ok->setObjectName(u"shapeOk"_s);
    cancel->setObjectName(u"shapeCancel"_s);
    layout->addWidget(buttons);
    connect(ok, &QPushButton::clicked, this, &ShapePanel::accepted);
    connect(cancel, &QPushButton::clicked, this, &ShapePanel::cancelled);
    reset();
    nameParts(false);
}

void ShapePanel::reset() {
    m_angle->setValue(360);
    m_follow->setChecked(true);
    m_diameter->setFormula(u"10"_s);
    m_operation->setCurrentIndex(0);
    m_list->clear();
    showProfile(0);
    showAxis({});
    showPath(0);
    refuse({});
}

void ShapePanel::showProfile(int regions) {
    if (m_kind == Kind::Sweep && regions == 0)
        m_profile->setText(tr("Circle (or click a region)"));
    else if (regions == 0)
        m_profile->setText(tr("Click a closed region"));
    else
        m_profile->setText(regions == 1 ? tr("1 region") : tr("%1 regions").arg(regions));
    if (m_diameterRow)
        static_cast<QFormLayout *>(m_fields->layout())->setRowVisible(m_diameterRow, regions == 0);
}

void ShapePanel::showAxis(const QString &line) { m_axis->setText(line.isEmpty() ? tr("Click a line") : line); }

void ShapePanel::showPath(int curves) {
    if (curves == 0)
        m_path->setText(tr("Click lines or arcs"));
    else
        m_path->setText(curves == 1 ? tr("1 curve") : tr("%1 curves").arg(curves));
}

void ShapePanel::addProfile(const QString &key, const QString &words) {
    auto *item = new QListWidgetItem(words, m_list);
    item->setData(Qt::UserRole, key);
    m_list->setCurrentItem(item);
    emit edited();
}

bool ShapePanel::removeProfile(const QString &key) {
    for (int i = 0; i < m_list->count(); ++i)
        if (m_list->item(i)->data(Qt::UserRole).toString() == key) {
            delete m_list->takeItem(i);
            emit edited();
            return true;
        }
    return false;
}

QStringList ShapePanel::profiles() const {
    QStringList keys;
    for (int i = 0; i < m_list->count(); ++i)
        keys << m_list->item(i)->data(Qt::UserRole).toString();
    return keys;
}

void ShapePanel::moveProfile(int by) {
    const int from = m_list->currentRow(), to = from + by;
    if (from < 0 || to < 0 || to >= m_list->count())
        return;
    auto *item = m_list->takeItem(from);
    m_list->insertItem(to, item);
    m_list->setCurrentRow(to);
    emit edited();
}

bool ShapePanel::read() {
    if (m_kind == Kind::Sweep && m_diameter->isVisible() && m_diameter->isEdited() && !m_diameter->enter()) {
        m_diameter->line()->setFocus();
        return false;
    }
    return true;
}

QJsonObject ShapePanel::arguments(bool roundProfile) const {
    QJsonObject args;
    if (m_kind == Kind::Revolve && m_angle->value() < 360)
        args.insert(u"angle"_s, m_angle->value());
    if (m_kind == Kind::Sweep) {
        if (m_upright->isChecked())
            args.insert(u"upright"_s, true);
        if (roundProfile) {
            args.insert(u"diameter"_s, m_diameter->formula());
            if (!m_diameter->create().isEmpty())
                args.insert(u"create"_s, createArgument(m_diameter->create()));
        }
    }
    if (const auto operation = m_operation->currentData().toString(); operation != QLatin1String(OPERATIONS[0]))
        args.insert(u"operation"_s, operation);
    return args;
}

void ShapePanel::refuse(const QString &reason) {
    m_problem->setText(reason);
    QPalette palette = m_problem->palette();
    palette.setColor(QPalette::WindowText, wrongColour(this->palette()));
    m_problem->setPalette(palette);
    static_cast<QFormLayout *>(m_fields->layout())->setRowVisible(m_problem, !reason.isEmpty());
}

void ShapePanel::nameParts(bool named) {
    for (const auto &[part, clause] : std::as_const(m_parts))
        part->setObjectName(named ? QString(clause) : QString());
}

QString ShapePanel::problem() const { return m_problem->text(); }

void ShapePanel::enter() {
    QWidget *first = m_operation;
    if (m_kind == Kind::Revolve)
        first = m_angle;
    else if (m_kind == Kind::Sweep && m_diameter->isVisibleTo(this))
        first = m_diameter->line();
    else if (m_kind == Kind::Loft)
        first = m_list;
    first->setFocus(Qt::OtherFocusReason);
    if (auto *line = qobject_cast<QLineEdit *>(first))
        line->selectAll();
}

/** Enter adds the step, in a list as in a field; Alt+Up and Alt+Down move a profile of a loft (A1). */
bool ShapePanel::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() == QEvent::KeyPress) {
        const auto *key = static_cast<QKeyEvent *>(event);
        if (watched == m_list && key->modifiers().testFlag(Qt::AltModifier) && (key->key() == Qt::Key_Up || key->key() == Qt::Key_Down)) {
            moveProfile(key->key() == Qt::Key_Up ? -1 : 1);
            return true;
        }
        const auto *box = qobject_cast<QComboBox *>(watched);
        if ((key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter) && !(box && box->view()->isVisible())) {
            emit accepted();
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}
