#include "seen_from.h"

#include "cards.h"
#include "flow_layout.h"
#include "interface_scale.h"
#include "project.h"
#include "screen_part.h"
#include "shape_picture.h"
#include "translations.h"

#include <QAbstractButton>
#include <QButtonGroup>
#include <QCheckBox>
#include <QEvent>
#include <QIcon>
#include <QLabel>
#include <QPainter>
#include <QPaintEvent>
#include <QPalette>
#include <QRect>
#include <QSignalBlocker>
#include <QSize>
#include <QToolButton>
#include <QVBoxLayout>

#include <array>
#include <cstddef>
#include <optional>

namespace {

const std::array<QString, 3> SIDES{QStringLiteral("top"), QStringLiteral("front"), QStringLiteral("side")};
constexpr QSize PICTURE(64, 44); ///< At 100 %: three beside each other in the narrowest rail.
constexpr double MARGIN = 5;

/** The chosen side has a line under it, as the other choices in a row have (ChoiceButton): a tint alone is not seen in high contrast. */
class SideButton : public QToolButton {
protected:
    void paintEvent(QPaintEvent *event) override {
        QToolButton::paintEvent(event);
        if (isChecked())
            QPainter(this).fillRect(QRect(0, height() - scaled(3), width(), scaled(3)), palette().color(QPalette::Highlight));
    }
};

} // namespace

SeenFrom::SeenFrom(Project &project, QWidget *parent)
    : QWidget(parent), m_group(new QButtonGroup(this)), m_inner(new QCheckBox(tr("With inner edges"))), m_note(new QLabel), m_side(SIDES[0]),
      m_reader(project, QStringLiteral("part_shapes"), [this](const QJsonObject &answer) { take(answer); }) {
    auto *layout = new QVBoxLayout(this);
    setScaledMargins(*layout, 0);
    setScaledSpacing(*layout, 4);
    layout->addWidget(new QLabel(tr("Seen from:")));
    auto *row = new FlowLayout; // a new line where the rail ends
    const std::array<QString, 3> names{tr("Top"), tr("Front"), tr("Side")};
    const std::array<const char *, 3> ids{"seenTop", "seenFront", "seenSide"};
    for (std::size_t i = 0; i < SIDES.size(); ++i) {
        auto *button = new SideButton;
        button->setObjectName(QLatin1StringView(ids[i]));
        button->setText(names[i]);
        button->setAccessibleName(tr("Seen from: %1").arg(names[i]));
        button->setCheckable(true);
        button->setFocusPolicy(Qt::StrongFocus);
        button->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        m_group->addButton(button, int(i));
        m_buttons[i] = button;
        row->addWidget(button);
    }
    layout->addLayout(row);
    m_group->setExclusive(true);
    m_inner->setObjectName(QStringLiteral("innerEdges"));
    m_inner->setToolTip(tr("Also takes the edges inside the outline that a cut would follow, such as holes and a boss"));
    layout->addWidget(m_inner);
    m_note->setObjectName(QStringLiteral("shapeNote"));
    m_note->setWordWrap(true);
    m_note->setTextFormat(Qt::PlainText);
    makeQuiet(*m_note, true);
    layout->addWidget(m_note);

    connect(m_group, &QButtonGroup::idClicked, this, [this](int i) {
        m_side = SIDES[std::size_t(i)];
        showSides();
        emit chosen();
    });
    connect(m_inner, &QCheckBox::clicked, this, [this](bool isOn) {
        m_wanted.insert(QStringLiteral("inner"), isOn);
        read();
        emit chosen();
    });
    connect(&project, &Project::changed, this, [this] {
        if (m_waits)
            read();
    });
    whenScaled(*this, [this] { drawPictures(); });
    showSides();
}

bool SeenFrom::inner() const { return m_inner->isChecked(); }

void SeenFrom::ask(const QString &sketch, const QJsonObject &part, const QString &side, bool inner) {
    auto wanted = part;
    wanted.insert(QStringLiteral("feature"), sketch);
    wanted.insert(QStringLiteral("inner"), inner);
    if (part[QLatin1String("file")] != m_wanted[QLatin1String("file")])
        m_sides = {}; // the pictures of another part are no help
    m_side = side;
    m_inner->setChecked(inner);
    if (wanted == m_wanted && (m_answer || m_reader.isRunning()))
        return showSides();
    m_wanted = wanted;
    read();
}

void SeenFrom::forget() {
    m_reader.cancel();
    m_wanted = {};
    m_answer.reset();
    m_sides = {};
    m_waits = false;
    showSides();
}

void SeenFrom::read() {
    m_answer.reset();
    m_waits = !m_reader.read(m_wanted); // while the model rebuilds: again after that
    showSides();
}

void SeenFrom::take(const QJsonObject &answer) {
    m_answer = answer;
    m_sides = answer[QLatin1String("sides")].toObject();
    const auto has = [this](const QString &side) { return m_sides[side].toObject().contains(QLatin1String("entities")); };
    if (!has(m_side))
        for (const auto &side : SIDES)
            if (has(side)) {
                m_side = side;
                break;
            }
    drawPictures();
    showSides();
}

std::optional<PartShape> SeenFrom::shape() const {
    if (!m_answer)
        return {};
    const auto side = m_sides[m_side].toObject();
    if (!side.contains(QLatin1String("entities")))
        return {};
    auto part = m_wanted;
    part.remove(QStringLiteral("feature"));
    part.remove(QStringLiteral("inner"));
    return PartShape{.part = part, .name = (*m_answer)[QLatin1String("name")].toString(), .side = m_side, .inner = inner(),
                     .entities = side[QLatin1String("entities")].toArray()};
}

QList<QAbstractButton *> SeenFrom::buttons() const {
    QList<QAbstractButton *> all;
    for (auto *button : m_buttons)
        if (button->isEnabled())
            all << button;
    if (m_inner->isEnabled())
        all << m_inner;
    return all;
}

/** Shows what can be chosen, and says that a shape is known or not. */
void SeenFrom::showSides() {
    const auto problem = m_answer && m_sides.isEmpty() ? (*m_answer)[QLatin1String("problem")].toString(tr("No shape could be made of this part")) : QString();
    for (std::size_t i = 0; i < SIDES.size(); ++i) {
        const auto side = m_sides[SIDES[i]].toObject();
        const bool isThere = side.contains(QLatin1String("entities"));
        const auto why = isThere ? QString() : !problem.isEmpty() ? problem : side[QLatin1String("refused")].toString(tr("The shape is still being made"));
        m_buttons[i]->setEnabled(isThere);
        m_buttons[i]->setToolTip(why);
        m_buttons[i]->setAccessibleDescription(why);
        m_buttons[i]->setChecked(SIDES[i] == m_side);
    }
    m_inner->setEnabled(!m_sides.isEmpty());
    const bool isHeld = m_answer && m_sides[m_side].toObject()[QLatin1String("heldAsOne")].toBool();
    m_note->setText(!problem.isEmpty() ? problem : isHeld ? tr("This shape is held together as one: its curves have no rules of their own") : QString());
    if (!problem.isEmpty())
        showsWordsFrom(*m_note, WordsFrom::core);
    m_note->setVisible(!m_note->text().isEmpty());
    emit changed();
}

void SeenFrom::drawPictures() {
    const auto size = scaled(PICTURE);
    for (std::size_t i = 0; i < SIDES.size(); ++i) {
        const auto entities = m_sides[SIDES[i]].toObject()[QLatin1String("entities")].toArray();
        m_buttons[i]->setIconSize(size);
        m_buttons[i]->setIcon(QIcon(shapePicture(entities, false, size, scaled(MARGIN), palette(), devicePixelRatioF())));
    }
}

void SeenFrom::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        drawPictures();
}
