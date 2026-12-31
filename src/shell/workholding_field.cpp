#include "workholding_field.h"

#include "cards.h"
#include "focus_tip.h"
#include "interface_scale.h"
#include "length_field.h"
#include "operation_panel_parts.h"
#include "screen_part.h"
#include "theme.h"
#include "translations.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QRadioButton>
#include <QScopedValueRollback>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <tuple>
#include <utility>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

constexpr std::array KINDS{"clamps"_L1, "vise"_L1, "tape"_L1}; ///< The words of the core, in the order of Kind.
// A new clamp, in mm. The size is a start to be typed over, not that of a real clamp.
constexpr double LONG = 40, WIDE = 20, ABOVE = 15, REACH = 12;
constexpr double JAW_WIDTH = 100, JAW_HEIGHT = 25; ///< What the core takes when nobody typed it (R-CAM-022).

QLabel *wrapped(const QString &name) {
    auto *label = new QLabel;
    label->setObjectName(name);
    label->setWordWrap(true);
    return label;
}

QToolButton *button(const QString &name, const QString &text, const QString &tip) {
    auto *made = new QToolButton;
    made->setObjectName(name);
    made->setText(text);
    made->setToolTip(tip);
    return made;
}

} // namespace

WorkholdingField::WorkholdingField(Project &project, QWidget *parent)
    : QWidget(parent), m_kinds(new QButtonGroup(this)), m_clampPart(new QWidget), m_visePart(new QWidget), m_clampFields(new QWidget), m_check(new QWidget),
      m_list(rowList(u"clampList"_s, tr("Clamps"))), m_remove(crossOf(tr("Take this clamp away"))),
      m_pick(button(u"jawPick"_s, tr("Pick another face"), tr("The next face that you click in the view is the one in the jaws."))), m_x(new LengthField(project)),
      m_y(new LengthField(project)), m_width(new LengthField(project)), m_depth(new LengthField(project)), m_height(new LengthField(project)),
      m_jawWidth(new LengthField(project)), m_jawHeight(new LengthField(project)), m_face(wrapped(u"jawFace"_s)), m_text(wrapped(u"gripText"_s)),
      m_isChecked(new QCheckBox(tr("I have checked the grip"))) {
    auto *column = new QVBoxLayout(this);
    setScaledMargins(*column, 0);
    setScaledSpacing(*column, 2);
    // trace: R-CAM-022.C1
    for (const auto &[kind, text, name, tip] :
         {std::tuple{Clamps, tr("Spoilboard and clamps"), "holdClamps"_L1, tr("The blank lies on the board of the machine and clamps press it down.")},
          std::tuple{Vise, tr("Vise with soft jaws"), "holdVise"_L1, tr("Two jaws press the blank from the sides.")},
          std::tuple{Tape, tr("Tape"), "holdTape"_L1, tr("Double-sided tape between the blank and the board.")}}) {
        auto *choice = new QRadioButton(text);
        choice->setObjectName(name);
        choice->setToolTip(tip);
        m_kinds->addButton(choice, kind);
        column->addWidget(choice);
    }
    setFocusProxy(m_kinds->button(Clamps));
    addClamps(*column);
    addVise(*column);

    // trace: R-CAM-022.C4
    auto *said = new QVBoxLayout(m_check);
    setScaledMargins(*said, 0);
    setScaledSpacing(*said, 2);
    showsWordsFrom(*m_text, WordsFrom::core);
    said->addWidget(m_text);
    m_isChecked->setObjectName(u"gripChecked"_s);
    m_isChecked->setToolTip(tr("Pull at the blank and look at it from the side. HackCAD cannot measure how hard it is held, and asks again when the blank or what holds it changes."));
    showsTipOnFocus(*m_isChecked);
    said->addWidget(m_isChecked);
    connect(m_isChecked, &QCheckBox::clicked, this, [this](bool isChecked) {
        m_confirmed = isChecked ? m_key : QString();
        change();
    });

    connect(m_kinds, &QButtonGroup::idClicked, this, [this] {
        showParts();
        change();
        emit pickingChanged();
    });
    showParts();
}

void WorkholdingField::addClamps(QVBoxLayout &column) {
    auto *part = new QVBoxLayout(m_clampPart);
    setScaledMargins(*part, 0);
    setScaledSpacing(*part, 4);
    part->addWidget(m_list);
    auto *buttons = new QHBoxLayout;
    auto *add = button(u"clampAdd"_s, tr("Add a clamp"), tr("Puts a clamp on the edge of the blank. Move it with its numbers to where your real one is."));
    m_remove->setObjectName(u"clampRemove"_s);
    buttons->addWidget(add);
    buttons->addWidget(m_remove);
    buttons->addStretch(1);
    part->addLayout(buttons);
    auto *form = formOf(*m_clampFields);
    for (const auto &[field, name, text, tip] :
         {std::tuple{m_x, "clampX"_L1, tr("From the left"), tr("From the left edge of the blank to the left edge of the clamp. Less than 0 is beside the blank.")},
          std::tuple{m_y, "clampY"_L1, tr("From the front"), tr("From the front edge of the blank to the front edge of the clamp. Less than 0 is in front of the blank.")},
          std::tuple{m_width, "clampWidth"_L1, tr("Along X"), tr("How wide the clamp is from left to right.")},
          std::tuple{m_depth, "clampDepth"_L1, tr("Along Y"), tr("How long the clamp is from front to back.")},
          std::tuple{m_height, "clampHeight"_L1, tr("Height"), tr("From the underside of the blank to the highest point of the clamp, with its screw.")}}) {
        field->setObjectName(name);
        field->setAccessibleName(text);
        field->explain(tip);
        form->addRow(text, field);
        connect(field, &LengthField::lengthChanged, this, &WorkholdingField::readClamp);
    }
    part->addWidget(m_clampFields);
    column.addWidget(m_clampPart);
    connect(add, &QToolButton::clicked, this, &WorkholdingField::addClamp);
    connect(m_remove, &QToolButton::clicked, this, [this] {
        const auto row = m_list->currentRow();
        if (row < 0)
            return;
        m_clamps.removeAt(row);
        showClamps(std::min<qsizetype>(row, m_clamps.size() - 1));
        change();
    });
    connect(m_list, &QListWidget::currentRowChanged, this, &WorkholdingField::showClamp);
}

void WorkholdingField::addVise(QVBoxLayout &column) {
    auto *part = new QVBoxLayout(m_visePart);
    setScaledMargins(*part, 0);
    setScaledSpacing(*part, 4);
    part->addWidget(m_face);
    part->addWidget(m_pick, 0, Qt::AlignLeft);
    m_pick->setCheckable(true);
    connect(m_pick, &QToolButton::toggled, this, [this] {
        refuse({});
        emit pickingChanged();
    });
    auto *fields = new QWidget;
    auto *form = formOf(*fields);
    for (const auto &[field, name, text, tip] : {std::tuple{m_jawWidth, "jawWidth"_L1, tr("Jaw width"), tr("How long the soft jaws are along the blank.")},
                                                 std::tuple{m_jawHeight, "jawHeight"_L1, tr("Jaw height"), tr("How much of the height of the blank the soft jaws touch.")}}) {
        field->setObjectName(name);
        field->setAccessibleName(text);
        field->explain(tip);
        form->addRow(text, field);
        connect(field, &LengthField::lengthChanged, this, &WorkholdingField::change);
    }
    part->addWidget(fields);
    column.addWidget(m_visePart);
}

void WorkholdingField::showParts() {
    const int kind = m_kinds->checkedId();
    m_clampPart->setVisible(kind == Clamps);
    m_visePart->setVisible(kind == Vise);
    m_list->setVisible(!m_clamps.isEmpty());
    m_remove->setVisible(!m_clamps.isEmpty());
    m_clampFields->setVisible(!m_clamps.isEmpty());
    const bool hasFace = !m_faceName.isEmpty();
    m_pick->setVisible(hasFace);
    if (!m_face->property("why").toBool())
        m_face->setText(hasFace && !m_pick->isChecked() ? tr("✓ 1 face") : tr("Click the face that sits in the jaws"));
}

/** Fills the list and chooses a clamp in it. */
void WorkholdingField::showClamps(qsizetype chosen) {
    {
        const QScopedValueRollback showing(m_isShowing, true);
        m_list->clear();
        for (qsizetype i = 0; i < m_clamps.size(); ++i)
            m_list->addItem(tr("Clamp %1").arg(i + 1));
        m_list->setCurrentRow(static_cast<int>(chosen));
    }
    showParts();
    fitRows(*m_list);
    showClamp();
}

void WorkholdingField::showClamp() {
    const auto row = m_list->currentRow();
    if (m_isShowing || row < 0 || row >= m_clamps.size())
        return;
    const auto clamp = m_clamps[row].toObject();
    for (const auto &[field, name] : {std::pair{m_x, "x"_L1}, std::pair{m_y, "y"_L1}, std::pair{m_width, "width"_L1}, std::pair{m_depth, "depth"_L1}, std::pair{m_height, "height"_L1}})
        field->setLength(clamp[name].toDouble());
}

void WorkholdingField::readClamp() {
    const auto row = m_list->currentRow();
    if (row < 0 || row >= m_clamps.size())
        return;
    auto clamp = m_clamps[row].toObject();
    clamp[u"x"_s] = m_x->length();
    clamp[u"y"_s] = m_y->length();
    for (const auto &[field, name] : {std::pair{m_width, u"width"_s}, std::pair{m_depth, u"depth"_s}, std::pair{m_height, u"height"_s}}) {
        if (field->length() > 0)
            clamp[name] = field->length();
        else
            field->setLength(clamp[name].toDouble()); // a clamp without a size is none
    }
    m_clamps[row] = clamp;
    change();
}

/** One on each side of the blank in turn, so that a member sees at once what the numbers mean. */
void WorkholdingField::addClamp() {
    const auto side = m_clamps.size() % 4;
    const bool isAlongX = side < 2;
    const double wide = isAlongX ? LONG : WIDE, deep = isAlongX ? WIDE : LONG;
    const double x = side == 0 ? REACH - LONG : side == 1 ? m_alongX - REACH : (m_alongX - wide) / 2, y = side == 2 ? REACH - LONG : side == 3 ? m_alongY - REACH : (m_alongY - deep) / 2;
    m_clamps << QJsonObject{{u"x"_s, x}, {u"y"_s, y}, {u"width"_s, wide}, {u"depth"_s, deep}, {u"height"_s, m_thickness + ABOVE}};
    showClamps(m_clamps.size() - 1);
    change();
}

void WorkholdingField::change() {
    if (!m_isShowing)
        emit changed();
}

QJsonObject WorkholdingField::holding() const {
    const int kind = m_kinds->checkedId();
    auto holding = m_rest;
    holding[u"kind"_s] = kind < 0 ? u"none"_s : QString(KINDS[static_cast<std::size_t>(kind)]);
    if (!m_clamps.isEmpty())
        holding[u"clamps"_s] = m_clamps;
    if (m_jawWidth->length() > 0 && m_jawHeight->length() > 0)
        holding[u"jaw"_s] = QJsonObject{{u"width"_s, m_jawWidth->length()}, {u"height"_s, m_jawHeight->length()}};
    if (!m_faceName.isEmpty())
        holding[u"face"_s] = m_faceName;
    if (!m_confirmed.isEmpty())
        holding[u"confirmed"_s] = m_confirmed;
    return holding;
}

void WorkholdingField::setHolding(const QJsonObject &holding) {
    const QScopedValueRollback showing(m_isShowing, true);
    m_rest = holding;
    for (const auto field : {"kind"_L1, "clamps"_L1, "jaw"_L1, "face"_L1, "confirmed"_L1})
        m_rest.remove(field);
    m_clamps = holding["clamps"_L1].toArray();
    m_faceName = holding["face"_L1].toObject();
    m_confirmed = holding["confirmed"_L1].toString();
    const auto jaw = holding["jaw"_L1];
    m_jawWidth->setLength(jaw["width"_L1].toDouble(JAW_WIDTH));
    m_jawHeight->setLength(jaw["height"_L1].toDouble(JAW_HEIGHT));
    const auto kind = std::ranges::find(KINDS, holding["kind"_L1].toString());
    clearChoice(*m_kinds);
    if (kind != KINDS.end())
        m_kinds->button(static_cast<int>(kind - KINDS.begin()))->setChecked(true);
    m_pick->setChecked(false);
    refuse({});
    m_isShowing = false;
    showClamps(m_clamps.isEmpty() ? -1 : 0);
    showGrip({});
}

void WorkholdingField::setBlank(double alongX, double alongY, double thickness) {
    m_alongX = alongX;
    m_alongY = alongY;
    m_thickness = thickness;
}

bool WorkholdingField::isPicking() const { return m_kinds->checkedId() == Vise && (m_faceName.isEmpty() || m_pick->isChecked()); }

void WorkholdingField::setFace(const QJsonObject &face) {
    m_faceName = face;
    m_pick->setChecked(false);
    refuse({});
    emit pickingChanged();
    change();
}

void WorkholdingField::refuse(const QString &why) {
    m_face->setProperty("why", !why.isEmpty());
    m_face->setText(why);
    colourWords(*m_face, why.isEmpty() ? palette().color(QPalette::WindowText) : wrongColour(palette()));
    showParts();
}

// trace: R-CAM-022.C4, R-CAM-022.C6, R-CAM-022.C7
void WorkholdingField::showGrip(const std::optional<CamGrip> &grip) {
    m_check->setVisible(grip.has_value());
    m_key = grip ? grip->key : QString();
    if (!grip)
        return;
    m_text->setText(grip->isEnough ? u"✓ "_s + grip->text : grip->reasons.isEmpty() ? grip->text : grip->reasons.join(u'\n'));
    colourWords(*m_text, grip->isEnough ? rightColour(palette()) : checkColour(palette()));
    m_isChecked->setVisible(!grip->isEnough);
    m_isChecked->setChecked(grip->isConfirmed);
}
