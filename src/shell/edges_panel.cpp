#include "edges_panel.h"

#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "parameters.h"
#include "screen_part.h"
#include "step_edit.h"
#include "theme.h"
#include "value_field.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPalette>
#include <QPixmap>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;
using namespace operation_panel;

/** The colours of the groups, by letter, A first; they repeat after six, and the letters tell them apart (A1). */
constexpr std::array<QRgb, 6> COLOURS{0x2f7fd8, 0xd9822b, 0x2e9e57, 0x8e5cd0, 0x1a9aa0, 0xc8508a};

/** The sizes a new group has: the radius or first distance, the second distance, the angle in degrees. */
constexpr auto SIZE = QLatin1StringView("2");
constexpr auto SIZE2 = QLatin1StringView("2");
constexpr double ANGLE = 45;

} // namespace

QImage groupBadge(QChar letter, QSize size, double ratio) {
    const QSize pixels = scaled(size) * ratio;
    QImage picture(pixels, QImage::Format_RGBA8888_Premultiplied);
    picture.setDevicePixelRatio(ratio);
    picture.fill(Qt::transparent);
    QPainter painter(&picture);
    painter.setRenderHint(QPainter::Antialiasing);
    const QRectF box(0.5, 0.5, scaled(size.width()) - 1.0, scaled(size.height()) - 1.0);
    painter.setPen(QPen(QColor(255, 255, 255, 220), 1));
    painter.setBrush(EdgesPanel::colourOf(letter));
    painter.drawRoundedRect(box, box.height() / 4, box.height() / 4);
    QFont font = painter.font();
    font.setBold(true);
    font.setPixelSize(std::max(8, int(box.height() * 0.6)));
    painter.setFont(font);
    painter.setPen(Qt::white);
    painter.drawText(box, Qt::AlignCenter, QString(letter));
    return picture;
}

QColor EdgesPanel::colourOf(QChar letter) {
    const int index = std::max(0, letter.unicode() - u'A');
    return QColor::fromRgb(COLOURS[std::size_t(index) % COLOURS.size()]);
}

EdgesPanel::EdgesPanel(Project &project, QWidget *parent)
    : QWidget(parent), m_project(project), m_kinds(new QButtonGroup(this)), m_heads(new QButtonGroup(this)), m_corners(new QComboBox),
      m_type(new QComboBox), m_chain(new QCheckBox(tr("Tangent chain"))), m_flip(new QPushButton(tr("Flip side"))),
      m_inside(new QPushButton(tr("Inside corners"))), m_add(new QPushButton(tr("Add group"))), m_problem(new QLabel),
      m_warning(new QLabel), m_fields(new QWidget) {
    auto *layout = panelLayout(*this);
    auto *form = formOf(*m_fields);
    const auto named = [this](QWidget *part, QLatin1StringView clause, const QString &spoken) {
        nameScreenPart(*part, clause, spoken);
        m_parts.append({part, clause});
    };

    // Fillet or Chamfer: the same edges and groups either way (I3).
    auto *kinds = new QWidget;
    auto *kindsLayout = new QHBoxLayout(kinds);
    kindsLayout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*kindsLayout, 4);
    for (const auto &words : {tr("Fillet"), tr("Chamfer")}) {
        auto *button = new QToolButton;
        button->setText(words);
        button->setCheckable(true);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        m_kinds->addButton(button, m_kinds->buttons().size());
        kindsLayout->addWidget(button);
    }
    m_kinds->setExclusive(true);
    kinds->setObjectName(u"edgesKind"_s);
    kinds->setAccessibleName(tr("Fillet or chamfer"));
    form->addRow(kinds);
    connect(m_kinds, &QButtonGroup::idClicked, this, [this] {
        showKind();
        emit kindChanged();
        emit edited();
    });

    // E1: a row for each group; E3 is in each of them.
    auto *groups = new QWidget;
    m_groupList = new QVBoxLayout(groups);
    m_groupList->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*m_groupList, 6);
    named(groups, QLatin1StringView("SCR-MODEL-06.E1"), tr("Groups of edges"));
    form->addRow(groups);
    m_heads->setExclusive(true);
    connect(m_heads, &QButtonGroup::idClicked, this, [this](int group) { setActiveGroup(group); });

    // E2 and E5: the next group, and every inside edge of the body into the active group.
    m_add->setToolTip(tr("Starts the next letter; edges you click next go to it"));
    m_inside->setToolTip(tr("Picks every inside edge of the body into the active group"));
    named(m_add, QLatin1StringView("SCR-MODEL-06.E2"), tr("Add group"));
    named(m_inside, QLatin1StringView("SCR-MODEL-06.E5"), tr("Inside corners"));
    form->addRow(rowOf(m_add, m_inside));
    connect(m_add, &QPushButton::clicked, this, [this] {
        addGroup();
        changed();
    });
    connect(m_inside, &QPushButton::clicked, this, &EdgesPanel::insideWanted);

    // E4: on by default; a click on an edge takes all that go on from it smoothly.
    m_chain->setToolTip(tr("A click on an edge takes all edges that go on from it smoothly"));
    named(m_chain, QLatin1StringView("SCR-MODEL-06.E4"), tr("Tangent chain"));
    form->addRow(m_chain);
    connect(m_chain, &QCheckBox::toggled, this, [this] { changed(); });

    // E6, for a fillet: where three rounds meet.
    m_corners->addItem(tr("Standard"), u"standard"_s);
    m_corners->addItem(tr("Smooth blend"), u"smooth"_s);
    m_corners->setToolTip(tr("Smooth blend fills each corner where three or more rounds meet with one smooth patch"));
    m_corners->installEventFilter(this);
    m_cornersRow = addPart(m_parts, *form, tr("Corners"), m_corners, rowOf(m_corners), QLatin1StringView("SCR-MODEL-06.E6"));
    connect(m_corners, &QComboBox::currentIndexChanged, this, [this] { changed(); });

    // E7 and E8, for a chamfer: a second distance or an angle, and which face gets the first.
    m_type->addItem(tr("Equal distance"), u"equal"_s);
    m_type->addItem(tr("Two distances"), u"two"_s);
    m_type->addItem(tr("Distance + angle"), u"angle"_s);
    m_type->installEventFilter(this);
    m_typeRow = addPart(m_parts, *form, tr("Type"), m_type, rowOf(m_type), QLatin1StringView("SCR-MODEL-06.E7"));
    connect(m_type, &QComboBox::currentIndexChanged, this, [this] {
        showGroups();
        changed();
    });
    m_flip->setCheckable(true);
    m_flip->setToolTip(tr("Swaps which face of the active group's edges gets the first distance"));
    named(m_flip, QLatin1StringView("SCR-MODEL-06.E8"), tr("Flip side"));
    form->addRow(m_flip);
    connect(m_flip, &QPushButton::clicked, this, [this](bool flipped) {
        if (m_groups.empty())
            return;
        m_groups[std::size_t(m_active)].flip = flipped;
        changed();
    });

    for (auto *label : {m_problem, m_warning}) {
        label->setWordWrap(true);
        form->addRow(label);
    }
    m_problem->setObjectName(u"edgesProblem"_s);
    m_warning->setObjectName(u"edgesWarning"_s);

    addScrolled(*layout, m_fields);
    const auto buttons = addOkCancel(*layout, QLatin1StringView("edges"));
    m_ok = buttons.ok;
    connect(buttons.ok, &QPushButton::clicked, this, &EdgesPanel::accepted);
    connect(buttons.cancel, &QPushButton::clicked, this, &EdgesPanel::cancelled);
    reset();
    nameParts(false);
}

EdgesPanel::~EdgesPanel() = default;

void EdgesPanel::reset() {
    m_filling = true;
    while (!m_groups.empty())
        dropGroup(int(m_groups.size()) - 1);
    makeGroup(u'A');
    m_active = 0;
    m_kinds->button(0)->setChecked(true);
    m_chain->setChecked(true);
    m_corners->setCurrentIndex(0);
    m_type->setCurrentIndex(0);
    m_filling = false;
    showKind();
    refuse({});
    warn({});
    setAcceptable(true);
}

void EdgesPanel::load(bool chamfer, const QJsonObject &settings, const QJsonObject &formulas) {
    reset();
    setChamfer(chamfer);
    m_filling = true;
    m_chain->setChecked(settings[u"chain"_s].toBool(true));
    m_corners->setCurrentIndex(std::max(0, m_corners->findData(settings[u"corners"_s].toString(u"standard"_s))));
    m_type->setCurrentIndex(std::max(0, m_type->findData(settings[u"type"_s].toString(u"equal"_s))));
    std::uint32_t gone = 0x80000000u; // no body has so many edges
    QList<std::pair<int, QString>> same;
    for (const auto &value : settings[u"groups"_s].toArray()) {
        const auto group = value.toObject();
        const QString letter = group[u"letter"_s].toString();
        if (letter.isEmpty())
            continue;
        if (m_groups.front().letter != letter.front() || !m_groups.front().edges.isEmpty())
            makeGroup(letter.front());
        auto &made = m_groups.back();
        for (const auto &edge : group[u"edges"_s].toArray())
            made.edges.append({.name = edge.toObject(), .number = gone++});
        made.flip = group[u"flip"_s].toBool();
        made.size->setFormula(settingText(m_project, settings, formulas, u"size"_s + letter));
        if (settings.contains(u"size2"_s + letter))
            made.size2->setFormula(settingText(m_project, settings, formulas, u"size2"_s + letter));
        if (settings.contains(u"angle"_s + letter))
            made.angle->setValue(settings[u"angle"_s + letter].toDouble());
        if (const auto from = group[u"same"_s].toString(); !from.isEmpty())
            same.append({int(m_groups.size()) - 1, from});
    }
    if (m_groups.size() > 1 && m_groups.front().edges.isEmpty())
        dropGroup(0); // the first group of the step was not A
    m_active = 0;
    m_filling = false;
    showKind();
    showGroups();
    for (const auto &[group, letter] : same)
        setSameAs(group, letter);
}

bool EdgesPanel::isChamfer() const { return m_kinds->checkedId() == 1; }

void EdgesPanel::setChamfer(bool chamfer) {
    if (chamfer == isChamfer())
        return;
    m_kinds->button(chamfer ? 1 : 0)->setChecked(true);
    showKind();
    emit kindChanged();
    changed();
}

/** Shows the rows of a fillet or of a chamfer. */
void EdgesPanel::showKind() {
    const bool chamfer = isChamfer();
    auto &form = *static_cast<QFormLayout *>(m_fields->layout());
    form.setRowVisible(m_cornersRow, !chamfer);
    form.setRowVisible(m_typeRow, chamfer);
    form.setRowVisible(m_flip, chamfer);
    showGroups();
}

EdgesPanel::Group &EdgesPanel::makeGroup(QChar letter) {
    Group group;
    group.letter = letter;
    const QString name(letter);
    group.box = new QFrame;
    static_cast<QFrame *>(group.box)->setFrameShape(QFrame::StyledPanel);
    auto *grid = new QGridLayout(group.box);
    whenScaled(*group.box, [grid] { grid->setContentsMargins(scaled(6), scaled(4), scaled(6), scaled(4)); });
    setScaledSpacing(*grid, 4);

    group.head = new QToolButton;
    group.head->setCheckable(true);
    group.head->setAutoRaise(true);
    group.head->setText(name);
    group.head->setToolButtonStyle(Qt::ToolButtonIconOnly);
    whenScaled(*group.head, [head = group.head, letter] {
        head->setIcon(QIcon(QPixmap::fromImage(groupBadge(letter, {22, 18}, head->devicePixelRatioF()))));
        head->setIconSize(scaled(QSize(22, 18)));
    });
    group.head->setAccessibleName(tr("Group %1").arg(name));
    group.head->setToolTip(tr("Edges you click go to group %1").arg(name));
    group.count = new QLabel;
    group.size = new ValueField(m_project, u"length"_s);
    group.size->setFormula(SIZE);
    group.size2 = new ValueField(m_project, u"length"_s);
    group.size2->setFormula(SIZE2);
    group.angle = new QDoubleSpinBox;
    group.angle->setRange(1, 89);
    group.angle->setDecimals(1);
    group.angle->setSuffix(u"°"_s);
    group.angle->setValue(ANGLE);
    group.angle->setAccessibleName(tr("Angle of group %1").arg(name));
    group.angle->installEventFilter(this);
    group.size2->setLabel(tr("second distance of group %1").arg(name));
    group.size2->line()->setAccessibleName(tr("Second distance of group %1").arg(name));
    group.same = new QLabel;
    group.sameAs = new QComboBox;
    group.sameAs->setAccessibleName(tr("Group %1 takes its size from").arg(name));
    group.sameAs->setToolTip(tr("Another group whose size this one takes; type a parameter's name in the size to use a parameter"));
    group.sameAs->installEventFilter(this);
    auto *sameName = new QLabel(tr("Same as:"));
    sameName->setBuddy(group.sameAs);

    grid->addWidget(group.head, 0, 0);
    grid->addWidget(group.count, 0, 1);
    grid->addWidget(group.size, 0, 2);
    grid->addWidget(group.size2, 0, 3);
    grid->addWidget(group.angle, 0, 3);
    grid->addWidget(group.same, 0, 2, 1, 2);
    grid->addWidget(sameName, 1, 0, 1, 2);
    grid->addWidget(group.sameAs, 1, 2, 1, 2);
    grid->setColumnStretch(2, 1);
    grid->setColumnStretch(3, 1);

    for (auto *field : {group.size, group.size2}) {
        connect(field, &ValueField::entered, this, &EdgesPanel::accepted);
        connect(field->line(), &QLineEdit::textEdited, this, [this] { changed(); });
    }
    connect(group.angle, &QDoubleSpinBox::valueChanged, this, [this] { changed(); });
    connect(group.sameAs, &QComboBox::activated, this, [this] {
        showGroups();
        changed();
    });
    m_heads->addButton(group.head, int(m_groups.size()));
    m_groupList->addWidget(group.box);
    m_groups.push_back(group);
    showGroups();
    return m_groups.back();
}

/** Takes a group away; the IDs of the heads are the places of the groups again. */
void EdgesPanel::dropGroup(int group) {
    const QChar letter = m_groups[std::size_t(group)].letter;
    m_heads->removeButton(m_groups[std::size_t(group)].head);
    delete m_groups[std::size_t(group)].box;
    m_groups.erase(m_groups.begin() + group);
    for (std::size_t i = 0; i < m_groups.size(); ++i) {
        m_heads->setId(m_groups[i].head, int(i));
        if (sameAs(int(i)) == QString(letter))
            m_groups[i].sameAs->setCurrentIndex(0); // what it took its size from is gone; its own size is there again
    }
    m_active = std::clamp(m_active > group ? m_active - 1 : m_active, 0, std::max(0, int(m_groups.size()) - 1));
}

int EdgesPanel::addGroup() {
    QChar next = u'A';
    for (const auto &group : m_groups)
        next = std::max(next, QChar(group.letter.unicode() + 1));
    for (char16_t letter = u'A'; next > u'Z' && letter <= u'Z'; ++letter) // after Z, the first letter that is free
        if (std::ranges::none_of(m_groups, [&](const Group &group) { return group.letter == QChar(letter); }))
            next = QChar(letter);
    if (next > u'Z')
        return m_active;
    makeGroup(next);
    setActiveGroup(int(m_groups.size()) - 1);
    return m_active;
}

void EdgesPanel::setActiveGroup(int group) {
    if (group < 0 || group >= int(m_groups.size()))
        return;
    m_active = group;
    showGroups();
}

int EdgesPanel::groupOf(std::uint32_t number) const {
    for (std::size_t i = 0; i < m_groups.size(); ++i)
        if (std::ranges::any_of(m_groups[i].edges, [&](const PickedEdge &edge) { return edge.number == number; }))
            return int(i);
    return -1;
}

int EdgesPanel::edgeCount() const {
    int count = 0;
    for (const auto &group : m_groups)
        count += int(group.edges.size());
    return count;
}

void EdgesPanel::addEdges(const QList<PickedEdge> &edges) {
    if (m_groups.empty())
        return;
    for (const auto &edge : edges)
        if (groupOf(edge.number) < 0)
            m_groups[std::size_t(m_active)].edges.append(edge);
    changed();
}

void EdgesPanel::removeEdge(std::uint32_t number) {
    const int group = groupOf(number);
    if (group < 0)
        return;
    m_groups[std::size_t(group)].edges.removeIf([&](const PickedEdge &edge) { return edge.number == number; });
    if (m_groups[std::size_t(group)].edges.isEmpty() && m_groups.size() > 1) // S4
        dropGroup(group);
    changed();
}

void EdgesPanel::moveEdge(std::uint32_t number, int group) {
    const int from = groupOf(number);
    if (from < 0 || from == group || group < 0 || group >= int(m_groups.size()))
        return;
    const QChar target = m_groups[std::size_t(group)].letter;
    auto &edges = m_groups[std::size_t(from)].edges;
    const PickedEdge edge = *std::ranges::find_if(edges, [&](const PickedEdge &one) { return one.number == number; });
    edges.removeIf([&](const PickedEdge &one) { return one.number == number; });
    if (edges.isEmpty())
        dropGroup(from); // S4: the others keep their letters
    for (auto &one : m_groups)
        if (one.letter == target)
            one.edges.append(edge);
    changed();
}

void EdgesPanel::setSameAs(int group, const QString &letter) {
    auto &list = *m_groups[std::size_t(group)].sameAs;
    list.setCurrentIndex(std::max(0, list.findData(letter)));
    showGroups();
    changed();
}

QString EdgesPanel::sameAs(int group) const { return m_groups[std::size_t(group)].sameAs->currentData().toString(); }

bool EdgesPanel::chain() const { return m_chain->isChecked(); }

/** Shows each group: its letter, active or not, its edges, its sizes or "= A", and the groups it can take its sizes from. */
void EdgesPanel::showGroups() {
    const bool filling = std::exchange(m_filling, true);
    const bool chamfer = isChamfer();
    const QString type = m_type->currentData().toString();
    for (std::size_t i = 0; i < m_groups.size(); ++i) {
        auto &group = m_groups[i];
        const QString name(group.letter);
        group.head->setChecked(int(i) == m_active);
        const auto count = group.edges.size();
        group.count->setText(count == 1 ? tr("%1 · 1 edge ·").arg(name) : tr("%1 · %2 edges ·").arg(name).arg(count));
        const QString was = group.sameAs->currentData().toString();
        group.sameAs->clear();
        group.sameAs->addItem(u"—"_s, QString());
        for (const auto &other : m_groups)
            if (other.letter != group.letter)
                group.sameAs->addItem(QString(other.letter), QString(other.letter));
        group.sameAs->setCurrentIndex(std::max(0, group.sameAs->findData(was)));
        const QString same = group.sameAs->currentData().toString();
        group.same->setText(same.isEmpty() ? QString() : u"= "_s + same); // E3
        group.same->setVisible(!same.isEmpty());
        group.size->setVisible(same.isEmpty());
        group.size2->setVisible(same.isEmpty() && chamfer && type == u"two"_s);
        group.angle->setVisible(same.isEmpty() && chamfer && type == u"angle"_s);
        const QString what = chamfer ? tr("distance of group %1").arg(name) : tr("radius of group %1").arg(name);
        group.size->setLabel(what);
        group.size->line()->setAccessibleName(what);
    }
    if (!m_groups.empty())
        m_flip->setChecked(m_groups[std::size_t(m_active)].flip);
    m_filling = filling;
}

void EdgesPanel::changed() {
    showGroups();
    if (!m_filling)
        emit edited();
}

bool EdgesPanel::read() {
    for (const auto &group : m_groups)
        for (auto *field : {group.size, group.size2})
            if (field->isVisibleTo(this) && field->isEdited() && !field->enter()) {
                field->line()->setFocus();
                return false;
            }
    return true;
}

QJsonObject EdgesPanel::arguments() const {
    const bool chamfer = isChamfer();
    const QString type = m_type->currentData().toString();
    QJsonObject args;
    QJsonArray groups;
    QList<NewParameter> create;
    QStringList kept;
    for (const auto &group : m_groups)
        if (!group.edges.isEmpty())
            kept << QString(group.letter);
    for (const auto &group : m_groups) {
        if (group.edges.isEmpty())
            continue;
        const QString letter(group.letter);
        QJsonArray edges;
        for (const auto &edge : group.edges)
            edges.append(edge.name);
        QJsonObject one{{u"letter"_s, letter}, {u"edges"_s, edges}};
        const QString same = group.sameAs->currentData().toString();
        if (chamfer && group.flip)
            one.insert(u"flip"_s, true);
        if (kept.contains(same)) {
            one.insert(u"same"_s, same);
        } else {
            args.insert(u"size"_s + letter, group.size->liveFormula());
            create.append(group.size->create());
            if (chamfer && type == u"two"_s) {
                args.insert(u"size2"_s + letter, group.size2->liveFormula());
                create.append(group.size2->create());
            }
            if (chamfer && type == u"angle"_s)
                args.insert(u"angle"_s + letter, group.angle->value());
        }
        groups.append(one);
    }
    args.insert(u"groups"_s, groups);
    args.insert(u"chain"_s, chain());
    if (!chamfer && m_corners->currentData().toString() != u"standard"_s)
        args.insert(u"corners"_s, m_corners->currentData().toString());
    if (chamfer && type != u"equal"_s)
        args.insert(u"type"_s, type);
    if (!create.isEmpty())
        args.insert(u"create"_s, createArgument(create));
    return args;
}

void EdgesPanel::refuse(const QString &reason) {
    showProblem(*m_problem, *this, *static_cast<QFormLayout *>(m_fields->layout()), reason);
}

QString EdgesPanel::problem() const { return m_problem->text(); }

void EdgesPanel::warn(const QString &words) {
    m_warning->setText(words);
    QPalette palette = m_warning->palette();
    palette.setColor(QPalette::WindowText, checkColour(this->palette()));
    m_warning->setPalette(palette);
    static_cast<QFormLayout *>(m_fields->layout())->setRowVisible(m_warning, !words.isEmpty());
}

QString EdgesPanel::warning() const { return m_warning->text(); }

void EdgesPanel::setAcceptable(bool acceptable) { m_ok->setEnabled(acceptable); }

bool EdgesPanel::isAcceptable() const { return m_ok->isEnabled(); }

void EdgesPanel::enter() {
    if (m_groups.empty())
        return;
    auto &field = *m_groups[std::size_t(m_active)].size;
    if (!field.isVisibleTo(this))
        return;
    field.line()->setFocus(Qt::OtherFocusReason);
    field.line()->selectAll();
}

void EdgesPanel::nameParts(bool named) {
    for (const auto &[part, clause] : std::as_const(m_parts))
        part->setObjectName(named ? QString(clause) : QString());
}

/** Enter adds the step, in a list as in a field. */
bool EdgesPanel::eventFilter(QObject *watched, QEvent *event) {
    if (isEnter(watched, event)) {
        emit accepted();
        return true;
    }
    return QWidget::eventFilter(watched, event);
}
