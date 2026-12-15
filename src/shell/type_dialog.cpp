#include "type_dialog.h"

#include "cards.h"
#include "interface_scale.h"
#include "pictures.h"
#include "screen_part.h"
#include "short_label.h"
#include "steady_scroll_area.h"

#include <QCheckBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QScreen>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QUuid>
#include <QVBoxLayout>

#include <algorithm>

namespace {

constexpr int CARDS_IN_A_ROW = 4;

/** A padlock in the colour of the text beside it. */
class Lock : public QWidget {
public:
    Lock() { setScaledFixedSize(*this, {12, 14}); }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.scale(interfaceScale(), interfaceScale());
        const auto colour = palette().color(QPalette::PlaceholderText);
        painter.setPen(QPen(colour, 1.5));
        painter.drawArc(QRectF(3, 1, 6, 8), 0, 180 * 16);
        painter.drawLine(QPointF(3, 5), QPointF(3, 7));
        painter.drawLine(QPointF(9, 5), QPointF(9, 7));
        painter.setPen(Qt::NoPen);
        painter.setBrush(colour);
        painter.drawRoundedRect(QRectF(1, 6, 10, 7), 1.5, 1.5);
    }
};

/** A thin line between two rows. */
class Separator : public QWidget {
protected:
    void paintEvent(QPaintEvent *) override { QPainter(this).fillRect(rect(), separatorColour(palette())); }
};

} // namespace

void changeType(Project &project, const ProjectTypes &types, const QString &type, const QStringList &toolSets) {
    const auto used = project.usedType(types.profiles());
    const auto *chosen = types.type(type);
    if (!chosen)
        return;
    auto sets = toolSets;
    sets.removeIf([&](const QString &id) { return chosen->toolSets.contains(id); });
    // A project whose type is missing on this computer is shown as another one, and keeps its own until a different one is chosen.
    const auto id = type == used ? project.type() : type;
    if (id == project.type() && sets == project.toolSets())
        return;
    const QJsonObject args{{QStringLiteral("type"), id},
                           {QStringLiteral("basedOn"), chosen->basedOn},
                           {QStringLiteral("toolSets"), QJsonArray::fromStringList(sets)}};
    project.execute(QJsonDocument(QJsonObject{{QStringLiteral("schema"), 1},
                                              {QStringLiteral("id"), QUuid::createUuid().toString(QUuid::WithoutBraces)},
                                              {QStringLiteral("type"), QStringLiteral("set_type")},
                                              {QStringLiteral("args"), args}})
                        .toJson(QJsonDocument::Compact));
}

TypeDialog::TypeDialog(Project &project, const ProjectTypes &types, QWidget *parent)
    : QDialog(parent), m_project(project), m_types(types), m_type(project.usedType(types.profiles())), m_sets(project.toolSets()) {
    setObjectName(QStringLiteral("DLG-SHELL-01"));
    setWindowTitle(tr("Project type and tool sets"));
    auto *content = new QWidget;
    auto *parts = new QVBoxLayout(content);
    parts->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*parts, 12);
    const auto add = [parts](QLatin1StringView clause, const QString &title, QWidget *rows) {
        auto *part = new QWidget;
        nameScreenPart(*part, clause, title);
        auto *layout = new QVBoxLayout(part);
        layout->setContentsMargins(0, 0, 0, 0);
        setScaledSpacing(*layout, 12);
        layout->addWidget(boldLabel(title));
        layout->addWidget(rows);
        parts->addWidget(part);
    };
    auto *cards = makeTypes();
    add(QLatin1StringView("DLG-SHELL-01.E1"), tr("Project type"), cards);
    add(QLatin1StringView("DLG-SHELL-01.E2"), tr("Tool sets"), makeToolSets());
    parts->addStretch();
    makeRoomToHit(*content); // before anything asks how large it is

    auto *scroll = new SteadyScrollArea; // for many types, or large letters on a small screen
    scroll->setWidget(content);
    scroll->setFocusPolicy(Qt::NoFocus);
    auto *buttons = new QWidget;
    nameScreenPart(*buttons, QLatin1StringView("DLG-SHELL-01.E4"), tr("Apply or cancel"));
    auto *buttonRow = new QHBoxLayout(buttons);
    buttonRow->setContentsMargins(0, 0, 0, 0);
    auto *cancel = new QPushButton(tr("Cancel")), *apply = new QPushButton(tr("Apply"));
    cancel->setObjectName(QStringLiteral("cancelType"));
    apply->setObjectName(QStringLiteral("applyType"));
    cancel->setAutoDefault(false);
    apply->setDefault(true);
    buttonRow->addWidget(cancel);
    buttonRow->addWidget(apply);
    auto *stays = new QLabel(tr("Your model and units stay as they are"));
    nameScreenPart(*stays, QLatin1StringView("DLG-SHELL-01.E3"), stays->text());
    stays->setWordWrap(true);
    auto *bottom = new QHBoxLayout;
    bottom->addWidget(stays, 1);
    bottom->addWidget(buttons);
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 16);
    setScaledSpacing(*layout, 12);
    layout->addWidget(scroll, 1);
    layout->addLayout(bottom);

    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(apply, &QPushButton::clicked, this, [this] {
        const auto *type = m_types.type(m_type);
        m_sets.removeIf([&](const QString &id) { // what was chosen for another type, and does not show for this one
            return !m_project.toolSets().contains(id) && !(type && type->addable.contains(id));
        });
        changeType(m_project, m_types, m_type, m_sets);
        accept();
    });
    showRows();
    if (auto *current = cards->findChild<QWidget *>(QStringLiteral("type-") + m_type))
        current->setFocus();
    const auto wanted = [this, scroll, content, bottom] {
        const auto hint = content->sizeHint();
        const int width = std::min(std::max(hint.width(), scaled(734)), roomFor(*this).width() - scaled(34));
        const int height = std::max(hint.height(), scroll->contentHeight(width));
        return QSize(width + scaled(34), height + bottom->sizeHint().height() + scaled(46));
    };
    makeRoomToHit(*this);
    fitToScreen(*this, wanted());
    fitWhenScaled(*this, wanted);
}

/** A card for each type; the one of the project is chosen and has the focus. */
QWidget *TypeDialog::makeTypes() {
    auto *cards = new QWidget;
    auto *grid = new QGridLayout(cards);
    grid->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*grid, 10);
    int i = 0;
    for (const auto &type : m_types.types()) {
        auto *card = new TypeCard(TypeCard::Small, pictureOfType(type.basedOn), type.name, type.summary);
        card->setObjectName(QStringLiteral("type-") + type.id);
        card->setChecked(type.id == m_type);
        connect(card, &QRadioButton::toggled, this, [this, id = type.id](bool on) {
            if (on)
                choose(id);
        });
        grid->addWidget(card, i / CARDS_IN_A_ROW, i % CARDS_IN_A_ROW);
        ++i;
    }
    for (int column = 0; column < CARDS_IN_A_ROW; ++column)
        grid->setColumnStretch(column, 1);
    return cards;
}

/** A row for each tool set. Those that the type of the project has come first. */
QWidget *TypeDialog::makeToolSets() {
    auto *list = new QFrame;
    list->setFrameShape(QFrame::StyledPanel);
    auto *layout = new QVBoxLayout(list);
    setScaledMargins(*layout, 1);
    layout->setSpacing(0);
    auto sets = m_types.toolSets();
    const auto *type = m_types.type(m_type);
    std::stable_partition(sets.begin(), sets.end(), [&](const auto &set) { return type && type->toolSets.contains(set.id); });
    for (const auto &set : std::as_const(sets)) {
        Row row{set.id, set.summary, new QWidget, new QCheckBox(set.name), new ShortLabel(ShortLabel::Takes), new Lock, quietLabel({}),
                new Separator};
        row.choice->setObjectName(QStringLiteral("toolSet-") + set.id);
        auto bold = row.choice->font();
        bold.setBold(true);
        row.choice->setFont(bold);
        row.text->setForegroundRole(QPalette::PlaceholderText);
        auto *line = new QHBoxLayout(row.widget);
        setScaledMargins(*line, 8, 7, 8, 7);
        setScaledSpacing(*line, 10);
        line->addWidget(row.choice);
        line->addWidget(row.text, 1);
        line->addWidget(row.lock);
        line->addWidget(row.locked);
        whenScaled(*row.line, [line = row.line] { line->setFixedHeight(scaled(1)); });
        connect(row.choice, &QCheckBox::toggled, this, [this, id = set.id](bool on) {
            m_sets.removeAll(id);
            if (on)
                m_sets << id;
            // Back in the order of the project, so that a set that was off for a moment is no change.
            QStringList ordered;
            for (const auto &one : m_project.toolSets())
                if (m_sets.removeAll(one) > 0)
                    ordered << one;
            m_sets = ordered + m_sets;
            showRows();
        });
        layout->addWidget(row.line);
        layout->addWidget(row.widget);
        m_rows << row;
    }
    whenScaled(*this, [this] {
        int names = scaled(110);
        for (const auto &row : std::as_const(m_rows))
            names = std::max(names, row.choice->sizeHint().width());
        for (const auto &row : std::as_const(m_rows))
            row.choice->setMinimumWidth(names);
    });
    return list;
}

void TypeDialog::choose(const QString &type) {
    m_type = type;
    showRows();
}

/** Shows for each tool set whether the project will have it, and why that cannot be changed. */
void TypeDialog::showRows() {
    const auto *type = m_types.type(m_type);
    if (!type)
        return;
    bool first = true;
    for (const auto &row : std::as_const(m_rows)) {
        const bool included = type->toolSets.contains(row.id), chosen = m_sets.contains(row.id), had = m_project.toolSets().contains(row.id);
        {
            const QSignalBlocker quiet(row.choice);
            row.choice->setChecked(included || chosen);
        }
        row.choice->setEnabled(!included);
        const bool leaves = had && !chosen && !included;
        const auto text = leaves ? tr("Its tools will be hidden; what you made with them stays") : row.summary;
        row.text->showText(text);
        row.locked->setText(included ? tr("Part of %1").arg(type->name) : QString());
        row.choice->setAccessibleDescription(included ? row.locked->text() : text);
        row.lock->setVisible(included);
        row.locked->setVisible(included);
        const bool shown = included || had || type->addable.contains(row.id);
        row.widget->setVisible(shown);
        row.line->setVisible(shown && !first);
        first = first && !shown;
    }
}
