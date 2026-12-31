#include "bit_editor.h"

#include "bit_words.h"
#include "cards.h"
#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "screen_part.h"
#include "translations.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QRegularExpression>
#include <QSpinBox>

#include <algorithm>
#include <numeric>
#include <optional>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

constexpr int MOST_FLUTES = 12;
/** The sizes that a bit may be kept without. */
const QStringList MAY_BE_UNKNOWN{u"angle"_s, u"cornerRadius"_s, u"tipWidth"_s, u"pitch"_s};

QString textOf(double number) { return QLocale().toString(number, 'g', 6); }

/** A length as it is on the packet of the bit: 1/4 and 1 1/8 in, if it is a whole number of 64ths. */
QString inchText(double inches) {
    constexpr int PARTS = 64;
    const double parts = inches * PARTS;
    const int count = qRound(parts);
    if (parts != count || count % PARTS == 0)
        return textOf(inches);
    const int shared = std::gcd(count, PARTS);
    const auto fraction = u"%1/%2"_s.arg(count % PARTS / shared).arg(PARTS / shared);
    return count < PARTS ? fraction : u"%1 %2"_s.arg(count / PARTS).arg(fraction);
}

QComboBox *listOf(const QString &name, const QString &spokenName, const QList<BitWord> &words) {
    auto *list = new QComboBox;
    list->setObjectName(name);
    list->setAccessibleName(spokenName);
    for (const auto &[id, word] : words)
        list->addItem(word, id);
    operation_panel::mayBeNarrow(*list);
    return list;
}

} // namespace

void BitEditor::show(Number &number, const QJsonValue &value, bool isInches) {
    number.shown = value.isDouble() ? (isInches ? inchText(value.toDouble()) : textOf(value.toDouble())) : QString();
    number.field->setText(number.shown);
}

std::optional<double> BitEditor::numberIn(const QString &text) {
    static const QRegularExpression fraction(u"^(?:(\\d+)[ -])?(\\d+)/(\\d+)$"_s);
    const auto typed = text.trimmed();
    if (const auto parts = fraction.match(typed); parts.hasMatch()) {
        const double below = parts.captured(3).toDouble();
        return below > 0 ? std::optional(parts.captured(1).toDouble() + parts.captured(2).toDouble() / below) : std::nullopt;
    }
    bool isNumber = false;
    double number = QLocale().toDouble(typed, &isNumber);
    if (!isNumber)
        number = QLocale::c().toDouble(typed, &isNumber);
    return isNumber ? std::optional(number) : std::nullopt;
}

BitEditor::BitEditor(QWidget *parent)
    : QWidget(parent), m_name(new QLineEdit), m_drawer(new QLineEdit), m_isThere(new QCheckBox(tr("The bit is there"))), m_type(listOf(u"bitType"_s, tr("Type"), bitTypes())),
      m_flute(listOf(u"bitFlute"_s, tr("Cut"), bitFlutes())), m_unit(new QComboBox), m_materials(listOf(u"bitMaterial"_s, tr("Numbers for"), cutMaterials())),
      m_flutes(new QSpinBox), m_isCentreCutting(new QCheckBox(tr("Cuts at its centre"))), m_note(quietLabel({}, true)), m_form(operation_panel::formOf(*this)) {
    m_name->setObjectName(u"bitName"_s);
    m_form->addRow(tr("Shop name"), m_name);
    m_drawer->setObjectName(u"bitDrawer"_s);
    m_form->addRow(tr("Drawer"), m_drawer);
    m_isThere->setObjectName(u"bitIsThere"_s);
    m_isThere->setToolTip(tr("Turn it off for a bit that is known but lost, broken or lent. It is then not recommended."));
    m_form->addRow(m_isThere);
    m_form->addRow(tr("Type"), m_type);
    m_form->addRow(tr("Cut"), m_flute);
    m_unit->setObjectName(u"bitUnit"_s);
    m_unit->setAccessibleName(tr("Unit of the sizes"));
    m_unit->addItem(tr("in"), u"in"_s);
    m_unit->addItem(tr("mm"), u"mm"_s);
    m_form->addRow(tr("Sizes in"), m_unit);
    addNumber(*m_form, "diameter", tr("Diameter"), m_sizes);
    addNumber(*m_form, "angle", tr("Angle of the tip"), m_sizes);
    addNumber(*m_form, "tipWidth", tr("Width of the tip"), m_sizes)->setToolTip(tr("How wide the flat end of the point is: 0 when it is sharp. Leave it empty when nobody says, then lines come out a little wider than drawn."));
    addNumber(*m_form, "pitch", tr("Pitch"), m_sizes)->setToolTip(tr("From one turn of the thread to the next, such as 0.8 mm for M5. The feed of the tap comes from it."));
    addNumber(*m_form, "cornerRadius", tr("Corner radius"), m_sizes);
    addNumber(*m_form, "cuttingLength", tr("Cutting length"), m_sizes);
    addNumber(*m_form, "reach", tr("Reach"), m_sizes)->setToolTip(tr("How far it goes in before the collet touches the work."));
    addNumber(*m_form, "shank", tr("Shank"), m_sizes);
    m_flutes->setObjectName(u"bitFlutes"_s);
    m_flutes->setRange(1, MOST_FLUTES);
    m_form->addRow(tr("Flutes"), m_flutes);
    m_isCentreCutting->setObjectName(u"bitCentreCutting"_s);
    m_isCentreCutting->setToolTip(tr("Turn it on when its maker says so. Only then may the bit go straight down where there is no room for a ramp."));
    m_form->addRow(m_isCentreCutting);

    m_form->addRow(tr("Numbers for"), m_materials);
    addNumber(*m_form, "chipLoad", tr("Chip load"), m_cutting)->setToolTip(tr("How much each cutting edge takes off per turn, as the maker of the bit gives it. Without it HackCAD works out no feed."));
    addNumber(*m_form, "depthPerPass", tr("Depth per pass"), m_cutting);
    addNumber(*m_form, "speed", tr("Spindle speed"), m_cutting)->setToolTip(tr("In turns per minute."));
    m_note->setObjectName(u"bitNote"_s);
    m_note->setWordWrap(true);
    showsWordsFrom(*m_note, WordsFrom::data);
    m_form->addRow(m_note);

    connect(m_type, &QComboBox::currentIndexChanged, this, &BitEditor::showType);
    connect(m_materials, &QComboBox::activated, this, [this] {
        const auto wanted = m_materials->currentData().toString();
        if (!keepCutting()) // the numbers that are typed belong to the material before
            m_materials->setCurrentIndex(m_materials->findData(m_material));
        else
            showMaterial(wanted);
    });
    showBit({});
}

QLineEdit *BitEditor::addNumber(QFormLayout &form, const char *key, const QString &name, QList<Number> &numbers) {
    auto *field = new QLineEdit;
    field->setObjectName(u"bit-"_s + QLatin1StringView(key));
    field->setAccessibleName(name);
    form.addRow(name, field);
    numbers << Number{.key = key, .field = field, .name = name};
    return field;
}

void BitEditor::showBit(const QJsonObject &bit) {
    m_bit = bit;
    m_problem.clear();
    m_name->setText(bit["name"_L1].toString());
    m_drawer->setText(bit["drawer"_L1].toString());
    m_isThere->setChecked(bit["owner"_L1].toString() == "builtIn"_L1 || bit["inDrawer"_L1].toBool(true));
    m_type->setCurrentIndex(std::max(0, m_type->findData(bit["type"_L1].toString())));
    m_flute->setCurrentIndex(std::max(0, m_flute->findData(bit["flute"_L1].toString())));
    m_unit->setCurrentIndex(std::max(0, m_unit->findData(bit["unit"_L1].toString())));
    m_flutes->setValue(bit["flutes"_L1].toInt(2));
    m_isCentreCutting->setChecked(bit["centreCutting"_L1].toBool());
    const bool isInches = m_unit->currentData().toString() == "in"_L1;
    for (auto &size : m_sizes)
        show(size, bit[QLatin1StringView(size.key)], isInches && size.key != "angle"_L1);
    showType();
    showCutting();
}

void BitEditor::showMaterial(const QString &id) {
    if (const int row = m_materials->findData(id); row >= 0)
        m_materials->setCurrentIndex(row);
    showCutting();
}

/** Only the sizes that a bit of this type has. */
void BitEditor::showType() {
    const auto type = m_type->currentData().toString();
    const bool hasAngle = QStringList{u"v_bit"_s, u"countersink"_s, u"tapered_ball"_s, u"drill"_s}.contains(type);
    const bool hasRadius = QStringList{u"ball"_s, u"bull_nose"_s, u"tapered_ball"_s}.contains(type);
    for (const auto &size : std::as_const(m_sizes)) {
        if (size.key == "angle"_L1)
            m_form->setRowVisible(size.field, hasAngle);
        if (size.key == "cornerRadius"_L1)
            m_form->setRowVisible(size.field, hasRadius);
        if (size.key == "tipWidth"_L1)
            m_form->setRowVisible(size.field, type == "v_bit"_L1);
        if (size.key == "pitch"_L1)
            m_form->setRowVisible(size.field, type == "tap"_L1);
    }
}

void BitEditor::showCutting() {
    m_material = m_materials->currentData().toString();
    const auto cutting = m_bit.value("cutting"_L1)[m_material].toObject();
    for (auto &number : m_cutting)
        show(number, cutting[QLatin1StringView(number.key)]);
    m_note->setText(cutting["note"_L1].toString());
    m_form->setRowVisible(m_note, !m_note->text().isEmpty());
}

/** Puts a typed number into `into`; an empty field takes it out, and a field nobody changed keeps all its digits. */
bool BitEditor::take(const Number &number, QJsonObject &into) {
    const auto key = QLatin1StringView(number.key);
    const auto text = number.field->text().trimmed();
    if (into.value(key).isDouble() && text == number.shown)
        return true;
    into.remove(key);
    if (text.isEmpty())
        return true;
    const auto value = numberIn(text);
    if (!value) {
        m_problem = tr("%1: “%2” is not a number").arg(number.name, text);
        return false;
    }
    into.insert(key, *value);
    return true;
}

bool BitEditor::keepCutting() {
    auto all = m_bit.value("cutting"_L1).toObject();
    const auto before = all.value(m_material).toObject();
    auto cutting = before;
    for (const auto &number : std::as_const(m_cutting))
        if (!take(number, cutting))
            return false;
    if (cutting == before)
        return true;
    cutting.remove("note"_L1); // it says where the numbers before came from
    if (cutting.isEmpty())
        all.remove(m_material);
    else
        all.insert(m_material, cutting);
    m_bit.insert("cutting"_L1, all);
    return true;
}

// trace: R-CAM-005.C1, R-CAM-005.C3
std::optional<QJsonObject> BitEditor::bit() {
    m_problem.clear();
    if (!keepCutting())
        return {};
    auto bit = m_bit;
    bit.insert("id"_L1, m_bit.value("id"_L1).toString()); // empty for a new one
    bit.insert("name"_L1, m_name->text().trimmed());
    bit.insert("drawer"_L1, m_drawer->text().trimmed());
    bit.insert("inDrawer"_L1, m_isThere->isChecked());
    bit.insert("type"_L1, m_type->currentData().toString());
    bit.insert("flute"_L1, m_flute->currentData().toString());
    bit.insert("unit"_L1, m_unit->currentData().toString());
    bit.insert("flutes"_L1, m_flutes->value());
    if (m_isCentreCutting->isChecked() || bit.contains("centreCutting"_L1))
        bit.insert("centreCutting"_L1, m_isCentreCutting->isChecked());
    for (const auto &size : std::as_const(m_sizes)) {
        const auto key = QLatin1StringView(size.key);
        if (!m_form->isRowVisible(size.field)) { // not a size of this type
            bit.remove(key);
            continue;
        }
        if (!take(size, bit))
            return {};
        if (!bit.contains(key) && !MAY_BE_UNKNOWN.contains(key)) {
            m_problem = tr("%1 is missing").arg(size.name);
            return {};
        }
    }
    return bit;
}
