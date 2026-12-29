#include "geometric_panel.h"

#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "picture_button.h"
#include "project.h"
#include "screen_part.h"
#include "sheet_symbols.h"
#include "translations.h"
#include "value_field.h"
#include "wrapped_label.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPalette>
#include <QPen>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <cstddef>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

/** The symbol of a characteristic, as large as a button takes it. */
void drawPicture(QPainter &painter, const QPalette &palette, const QJsonObject &ink) {
    constexpr double SIDE = PictureButton::SIDE, PER_MM = SIDE / 6.0;
    drawInk(painter, ink, [](const QPointF &point) { return QPointF(SIDE / 2 + point.x() * PER_MM, SIDE / 2 - point.y() * PER_MM); }, PER_MM,
            QPen(palette.color(QPalette::ButtonText), 1.4, Qt::SolidLine, Qt::RoundCap));
}

} // namespace

GeometricPanel::GeometricPanel(Project &project, QWidget *parent) : ToolPanel(parent), m_project(project) {
    build();
    clear();
}

void GeometricPanel::build() {
    nameScreenPart(*this, "SCR-DRAW-01.E8"_L1, tr("Tolerance"));
    auto *layout = panelLayout(*this);
    auto *fields = new QWidget;
    auto *parts = new QVBoxLayout(fields);
    setScaledMargins(*parts, 0);
    setScaledSpacing(*parts, 8);
    m_name = new WrappedLabel;
    m_name->setObjectName(u"geometricFace"_s);
    showsWordsFrom(*m_name, WordsFrom::core);
    parts->addWidget(m_name);
    m_asDatum = new QPushButton;
    m_asDatum->setObjectName(u"geometricAsDatum"_s);
    m_asDatum->setAutoDefault(false);
    m_asDatum->setToolTip(tr("Gives the face a letter, so that other faces can be measured from it"));
    connect(m_asDatum, &QPushButton::clicked, this, &GeometricPanel::datumWanted);
    parts->addWidget(m_asDatum, 0, Qt::AlignLeft);

    parts->addWidget(headingOf(tr("What must be right")));
    m_choices = new QWidget;
    auto *grid = new QGridLayout(m_choices);
    setScaledMargins(*grid, 0);
    setScaledSpacing(*grid, 4);
    parts->addWidget(m_choices);
    m_meaning = new WrappedLabel;
    m_meaning->setObjectName(u"geometricMeaning"_s);
    showsWordsFrom(*m_meaning, WordsFrom::core);
    parts->addWidget(m_meaning);

    auto *form = formOf(*new QWidget);
    parts->addWidget(form->parentWidget());
    m_value = new ValueField(m_project, u"length"_s);
    m_value->setAsking(false);
    m_value->setMayBeEmpty(true);
    m_value->setLabel(tr("tolerance"));
    m_value->setObjectName(u"geometricValue"_s);
    m_value->line()->setAccessibleName(tr("Value"));
    auto *value = new QLabel(tr("Value"));
    value->setBuddy(m_value->line());
    form->addRow(value, m_value);
    connect(m_value->line(), &QLineEdit::textEdited, this, [this] {
        m_isTyped = true;
        touched();
    });
    connect(m_value, &ValueField::entered, this, &GeometricPanel::accepted);

    m_datumBox = new QWidget;
    auto *datums = new QVBoxLayout(m_datumBox);
    setScaledMargins(*datums, 0);
    setScaledSpacing(*datums, 6);
    datums->addWidget(headingOf(tr("Datums")));
    m_datumNote = new WrappedLabel;
    m_datumNote->setText(tr("The faces to measure from. Click them on the sheet, the most important first; each one gets a letter."));
    m_datumNote->setObjectName(u"geometricDatumNote"_s);
    datums->addWidget(m_datumNote);
    const QString names[] = {tr("First datum"), tr("Second datum"), tr("Third datum")};
    for (std::size_t i = 0; i < m_lists.size(); ++i) {
        auto *list = new QComboBox;
        list->setObjectName(u"geometricDatum-"_s + QString::number(i + 1));
        list->setAccessibleName(names[i]);
        showsWordsFrom(*list, WordsFrom::core); // the names of faces
        mayBeNarrow(*list);
        datums->addWidget(list);
        connect(list, &QComboBox::activated, this, [this] {
            m_letters = this->datums();
            touched();
        });
        m_lists[i] = list;
    }
    parts->addWidget(m_datumBox);
    parts->addStretch(1);
    addScrolled(*layout, fields);

    m_form = addFoot(*layout);
    m_problem = new QLabel;
    m_problem->setObjectName(u"geometricProblem"_s);
    m_problem->setWordWrap(true);
    showsWordsFrom(*m_problem, WordsFrom::core);
    m_form->addRow(m_problem);
    const auto buttons = addOkCancel(*layout, "geometric"_L1);
    connect(buttons.ok, &QPushButton::clicked, this, &GeometricPanel::accepted);
    connect(buttons.cancel, &QPushButton::clicked, this, &GeometricPanel::cancelled);
    attachStatus(*this, *m_form, *m_problem, nullptr, *buttons.ok);
}

/** One button for each characteristic that the core knows, once. */
void GeometricPanel::makeButtons(const QJsonArray &characteristics) {
    if (!m_buttons.isEmpty())
        return;
    auto *grid = static_cast<QGridLayout *>(m_choices->layout());
    auto *one = new QButtonGroup(this);
    for (const auto &value : characteristics) {
        const auto rule = value.toObject();
        const auto id = rule["id"_L1].toString();
        auto *button = new PictureButton(characteristicName(id), [ink = rule["picture"_L1].toObject()](QPainter &painter, const QPalette &palette) { drawPicture(painter, palette, ink); },
                                         m_choices);
        button->setObjectName(u"geometric-"_s + id);
        button->setToolTip(coreWords(rule["meaning"_L1].toString()));
        button->setCheckable(true);
        button->setAutoDefault(false);
        button->setProperty("characteristic", id);
        one->addButton(button);
        grid->addWidget(button, m_buttons.size() / 2, m_buttons.size() % 2);
        connect(button, &QPushButton::clicked, this, [this, id] {
            choose(id);
            m_value->line()->setFocus();
            m_value->line()->selectAll();
        });
        m_buttons << button;
    }
}

void GeometricPanel::clear() {
    m_answer = {};
    m_characteristic.clear();
    m_letters.clear();
    m_isEdited = m_isTyped = false;
    m_value->setFormula({});
    m_name->clear();
    showState();
}

void GeometricPanel::showAnswer(const QJsonObject &answer) {
    m_answer = answer;
    makeButtons(answer["characteristics"_L1].toArray());
    m_name->setText(coreWords(answer["name"_L1].toString()));
    if (!m_isEdited)
        restore();
    else
        showState();
}

void GeometricPanel::restore() {
    m_isEdited = m_isTyped = false;
    m_characteristic = m_answer["characteristic"_L1].toString();
    m_letters.clear();
    for (const auto &letter : m_answer["chosen"_L1].toArray())
        m_letters << letter.toString();
    const double value = m_answer["value"_L1].toDouble();
    m_value->setFormula(value > 0 ? m_project.show(value).text : QString());
    showState();
}

QJsonObject GeometricPanel::rule() const {
    for (const auto &value : m_answer["characteristics"_L1].toArray())
        if (value.toObject()["id"_L1].toString() == m_characteristic)
            return value.toObject();
    return {};
}

void GeometricPanel::choose(const QString &characteristic) {
    m_characteristic = characteristic;
    touched();
}

void GeometricPanel::touched() {
    m_isEdited = true;
    showState();
    emit edited();
}

bool GeometricPanel::wantsDatum() const { return rule()["datum"_L1].toBool() && m_letters.size() < qsizetype(m_lists.size()); }

void GeometricPanel::addDatum(const QString &letter) {
    if (m_letters.contains(letter))
        return refuse(tr("Datum %1 is in the frame already").arg(letter));
    if (!wantsDatum())
        return;
    m_letters << letter;
    touched();
}

/** What the lists show, from the first on. */
QStringList GeometricPanel::datums() const {
    QStringList letters;
    for (const auto *list : m_lists)
        if (const auto letter = list->currentData().toString(); !letter.isEmpty())
            letters << letter;
    return letters;
}

void GeometricPanel::showDatums() {
    const auto all = m_answer["datums"_L1].toArray();
    m_datumBox->setVisible(rule()["datum"_L1].toBool());
    for (qsizetype i = 0; i < qsizetype(m_lists.size()); ++i) {
        auto *list = m_lists[std::size_t(i)];
        const QSignalBlocker quiet(list);
        list->clear();
        list->addItem(u"–"_s, QString());
        list->setItemData(0, tr("None"), Qt::AccessibleTextRole);
        for (const auto &value : all) {
            const auto datum = value.toObject();
            const auto letter = datum["letter"_L1].toString();
            list->addItem(u"%1 · %2"_s.arg(letter, coreWords(datum["name"_L1].toString())), letter);
        }
        const auto letter = m_letters.value(i);
        if (!letter.isEmpty() && list->findData(letter) < 0)
            list->addItem(tr("%1 · gone").arg(letter), letter);
        list->setCurrentIndex(letter.isEmpty() ? 0 : list->findData(letter));
        list->setVisible(i <= m_letters.size() && list->count() > 1); // the next free place, no more
    }
}

void GeometricPanel::showState() {
    const auto chosen = rule();
    for (auto *button : m_buttons) {
        const bool isIt = button->property("characteristic").toString() == m_characteristic;
        button->setChecked(isIt);
    }
    const auto meaning = coreWords(chosen["meaning"_L1].toString());
    m_meaning->setText(meaning.isEmpty() ? tr("Choose one to see what it asks for.") : meaning);
    showDatums();

    QString letter; // that this face has
    for (const auto &value : m_answer["datums"_L1].toArray())
        if (const auto datum = value.toObject(); datum["face"_L1].isObject() && datum["face"_L1] == m_answer["face"_L1])
            letter = datum["letter"_L1].toString();
    m_asDatum->setText(letter.isEmpty() ? tr("Use as datum") : tr("This is datum %1").arg(letter));
    m_asDatum->setVisible(!m_answer.contains("wrong"_L1)); // not in the panel of a frame that is there
    m_asDatum->setEnabled(letter.isEmpty() && m_answer["face"_L1].isObject());

    const auto misfit = coreWords(chosen["message"_L1].toString());
    refuse(!misfit.isEmpty() || m_isEdited ? misfit : coreWords(m_answer["wrong"_L1].toString()));
    setAcceptable(misfit.isEmpty() && !chosen.isEmpty() && !m_value->line()->text().trimmed().isEmpty() && (!chosen["datum"_L1].toBool() || !m_letters.isEmpty()));
}

bool GeometricPanel::enter() { return !m_isTyped || (m_value->enter() && !m_value->formula().isEmpty()); }

QJsonObject GeometricPanel::arguments() const {
    QJsonObject args{{u"characteristic"_s, m_characteristic}, {u"datums"_s, rule()["datum"_L1].toBool() ? QJsonArray::fromStringList(m_letters) : QJsonArray()}};
    if (m_isTyped)
        args.insert(u"value"_s, m_value->formula());
    return args;
}
