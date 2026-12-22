#include "export_choices.h"

#include "cards.h"
#include "choice_button.h"
#include "form_rows.h"
#include "project.h"
#include "screen_part.h"
#include "theme.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLocale>
#include <QRadioButton>
#include <QSignalBlocker>

#include <optional>
#include <utility>

namespace {

const QString STL = QStringLiteral("stl"), AP242 = QStringLiteral("ap242"), AP214 = QStringLiteral("ap214");

/** A row whose choices are one part with the name of its clause; gives the row of the choices. */
QHBoxLayout *addChoices(QGridLayout &form, QLatin1StringView clause, const QString &word) {
    auto *part = new QWidget;
    nameScreenPart(*part, clause, word);
    auto *row = newFormRow();
    part->setLayout(row);
    auto *line = newFormRow();
    line->addWidget(part);
    addFormRow(form, word, *part, line);
    return row;
}

} // namespace

ExportChoices::ExportChoices(QGridLayout &form, const Project &project, const std::optional<Settings::Export> &last, QObject *parent)
    : QObject(parent) {
    const auto view = project.query(QStringLiteral("export"));
    for (const auto &value : (view ? QJsonDocument::fromJson(*view).object() : QJsonObject())[QLatin1String("qualities")].toArray())
        m_distances[value.toObject()[QLatin1String("id")].toString()] =
            QLocale().toString(value.toObject()[QLatin1String("distance")].toDouble(), 'g', 6);

    addFormats(*addChoices(form, QLatin1StringView("DLG-EXPORT-01.E2"), tr("Format")), last ? last->format : QString());
    addQualities(*addChoices(form, QLatin1StringView("DLG-EXPORT-01.E3"), tr("Quality")), last ? last->quality : QString());

    m_onePerBody = new QCheckBox(tr("One file per body"));
    nameScreenPart(*m_onePerBody, QLatin1StringView("DLG-EXPORT-01.E4"), tr("One file per body"));
    m_onePerBody->setToolTip(tr("Off, all bodies go into one file, where they are in the project"));
    connect(m_onePerBody, &QCheckBox::toggled, this, [this](bool on) {
        (isStep() ? m_eachStep : m_eachStl) = on;
        emit changed();
    });
    auto *one = newFormRow();
    one->addWidget(m_onePerBody);
    one->addStretch();
    form.addLayout(one, form.rowCount(), 1);

    auto *units = addChoices(form, QLatin1StringView("DLG-EXPORT-01.E5"), tr("Units"));
    m_millimetres = new QRadioButton(tr("Millimetres"));
    m_millimetres->setObjectName(QStringLiteral("millimetres"));
    m_inches = new QRadioButton(tr("Inches"));
    m_inches->setObjectName(QStringLiteral("inches"));
    connect(m_inches, &QRadioButton::toggled, this, [this](bool on) {
        m_stlInInches = on;
        emit changed();
    });
    units->addWidget(m_millimetres);
    units->addWidget(m_inches);
    units->addStretch();
    showFormat();
}

ChoiceButton *ExportChoices::addChoice(QHBoxLayout &row, const QString &text, const QString &name) {
    auto *button = new ChoiceButton(text);
    button->setObjectName(name);
    button->setAutoDefault(false);
    row.addWidget(button);
    return button;
}

void ExportChoices::addFormats(QHBoxLayout &row, const QString &last) {
    auto *stl = addChoice(row, tr("STL"), QStringLiteral("format-stl"));
    stl->setToolTip(tr("Triangles, for a slicer"));
    auto *later = addChoice(row, tr("3MF"), QStringLiteral("format-3mf"));
    later->setEnabled(false);
    later->setToolTip(tr("Comes in a later version"));
    m_step = addChoice(row, tr("STEP"), QStringLiteral("format-step"));
    m_step->setToolTip(tr("Exact surfaces, for another CAD program"));
    m_form = new QComboBox;
    m_form->setObjectName(QStringLiteral("stepForm"));
    m_form->setAccessibleName(tr("Form of the STEP file"));
    m_form->addItem(tr("AP242"), AP242);
    m_form->addItem(tr("AP214"), AP214);
    m_form->setToolTip(tr("AP242 is the newer form. Choose AP214 for a program that cannot read it"));
    row.addWidget(m_form);
    for (const auto &[id, text] : {std::pair{QStringLiteral("dxf"), tr("DXF")}, {QStringLiteral("svg"), tr("SVG")}}) {
        auto *button = addChoice(row, text, QStringLiteral("format-") + id);
        button->setCheckable(false);
        button->setEnabled(false);
        button->setToolTip(tr("Lines for a laser or a cutter: select a flat face first, or right-click a face or a sketch ▸ Export for "
                              "cutting"));
        connect(button, &QAbstractButton::clicked, this, [this, id] { emit cuttingWanted(id); });
        m_cutting << button;
    }
    row.addStretch();
    (last == AP242 || last == AP214 ? m_step : stl)->setChecked(true);
    m_form->setCurrentIndex(last == AP214 ? 1 : 0);
    auto *one = new QButtonGroup(this);
    for (auto *button : {stl, later, m_step})
        one->addButton(button);
    for (auto *button : {stl, m_step})
        connect(button, &QAbstractButton::clicked, this, [this] {
            showFormat();
            emit changed();
        });
    connect(m_form, &QComboBox::currentIndexChanged, this, &ExportChoices::changed);
}

void ExportChoices::offerCutting() {
    for (auto *button : std::as_const(m_cutting)) {
        button->setEnabled(true);
        button->setToolTip(tr("Lines of the selected face for a laser or a cutter; continues in the next window"));
    }
}

void ExportChoices::addQualities(QHBoxLayout &row, const QString &last) {
    auto *one = new QButtonGroup(this);
    for (const auto &[id, text] : {std::pair{QStringLiteral("draft"), tr("Draft")},
                                   {QStringLiteral("normal"), tr("Normal")},
                                   {QStringLiteral("fine"), tr("Fine")}}) {
        auto *button = addChoice(row, text, QStringLiteral("quality-") + id);
        button->setProperty("quality", id);
        button->setChecked(id == QLatin1String("normal"));
        one->addButton(button);
        m_qualities << button;
        connect(button, &QAbstractButton::clicked, this, [this] {
            showDistance();
            emit changed();
        });
    }
    for (auto *button : std::as_const(m_qualities))
        if (button->property("quality").toString() == last)
            button->setChecked(true);
    m_tolerance = quietLabel({});
    m_tolerance->setObjectName(QStringLiteral("tolerance"));
    row.addWidget(m_tolerance);
    row.addStretch();
}

bool ExportChoices::isStep() const { return m_step->isChecked(); }

QString ExportChoices::format() const { return isStep() ? m_form->currentData().toString() : STL; }

QString ExportChoices::ending() const { return isStep() ? QStringLiteral("step") : STL; }

QString ExportChoices::quality() const {
    for (const auto *button : m_qualities)
        if (button->isChecked())
            return button->property("quality").toString();
    return QStringLiteral("normal");
}

bool ExportChoices::onePerBody() const { return m_onePerBody->isChecked(); }

bool ExportChoices::inInches() const { return m_inches->isChecked(); }

/** The choices that the format has, with what was chosen for it. */
void ExportChoices::showFormat() {
    const bool step = isStep();
    const QSignalBlocker noFiles(m_onePerBody), noUnit(m_inches); // one change, and it is told once
    m_form->setVisible(step);
    for (auto *button : std::as_const(m_qualities)) {
        button->setEnabled(!step);
        button->setToolTip(step ? tr("A STEP file has the exact surfaces, not triangles") : QString());
    }
    m_onePerBody->setChecked(step ? m_eachStep : m_eachStl);
    (!step && m_stlInInches ? m_inches : m_millimetres)->setChecked(true);
    for (auto *unit : {m_millimetres, m_inches})
        unit->setEnabled(!step);
    m_millimetres->setToolTip(step ? tr("A STEP file is always in millimetres, and says so") : QString());
    m_inches->setToolTip(step ? tr("A STEP file is always in millimetres, and says so")
                              : tr("An STL file does not say its unit: choose inches only for a program that reads it so"));
    showDistance();
}

void ExportChoices::showDistance() {
    m_tolerance->setText(isStep() ? tr("exact") : tr("%1 mm").arg(m_distances.value(quality())));
    m_tolerance->setToolTip(isStep() ? tr("The surfaces are written as they are")
                                     : tr("The largest distance between the triangles and the shape"));
}
