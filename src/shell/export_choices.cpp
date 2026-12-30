#include "export_choices.h"

#include "cards.h"
#include "choice_button.h"
#include "form_rows.h"
#include "project.h"
#include "screen_part.h"
#include "slicers.h"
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

#include <algorithm>
#include <optional>
#include <utility>

namespace {

const QString STL = QStringLiteral("stl"), THREE_MF = QStringLiteral("3mf"), AP242 = QStringLiteral("ap242"), AP214 = QStringLiteral("ap214");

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
    connect(m_onePerBody, &QCheckBox::toggled, this, [this](bool on) {
        if (!is3mf())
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

/** A format that goes on in a dialog of its own. */
ChoiceButton *ExportChoices::addOther(QHBoxLayout &row, const QString &text, const QString &format, bool can, const QString &tip) {
    auto *button = addChoice(row, text, QStringLiteral("format-") + format);
    button->setCheckable(false);
    button->setEnabled(can);
    button->setToolTip(tip);
    connect(button, &QAbstractButton::clicked, this, [this, format] { emit ownOptionsWanted(format); });
    return button;
}

void ExportChoices::addFormats(QHBoxLayout &row, const QString &last) {
    m_stl = addChoice(row, tr("STL"), QStringLiteral("format-stl"));
    m_stl->setToolTip(tr("Triangles, for a slicer"));
    m_3mf = addChoice(row, tr("3MF"), QStringLiteral("format-3mf"));
    m_3mf->setToolTip(tr("Triangles with their plates, colours and filament slots, for the slicer that opens it"));
    m_step = addChoice(row, tr("STEP"), QStringLiteral("format-step"));
    m_step->setToolTip(tr("Exact surfaces, for another CAD program"));
    m_form = new QComboBox;
    m_form->setObjectName(QStringLiteral("stepForm"));
    m_form->setAccessibleName(tr("Form of the STEP file"));
    m_form->addItem(tr("AP242"), AP242);
    m_form->addItem(tr("AP214"), AP214);
    m_form->setToolTip(tr("AP242 is the newer form. Choose AP214 for a program that cannot read it"));
    row.addWidget(m_form);
    const auto cutting = tr("Lines for a laser or a cutter: select a flat face or one sketch first, or right-click it ▸ Export for cutting");
    m_cutting = {addOther(row, tr("DXF"), QStringLiteral("dxf"), false, cutting), addOther(row, tr("SVG"), QStringLiteral("svg"), false, cutting)};
    addOther(row, tr("PDF"), QStringLiteral("pdf"), true, tr("The drawing sheets, to print; continues in the next window"));
    row.addStretch();
    (last == AP242 || last == AP214 ? m_step : last == THREE_MF ? m_3mf : m_stl)->setChecked(true);
    m_form->setCurrentIndex(last == AP214 ? 1 : 0);
    auto *one = new QButtonGroup(this);
    for (auto *button : {m_stl, m_3mf, m_step})
        one->addButton(button);
    for (auto *button : {m_stl, m_3mf, m_step})
        connect(button, &QAbstractButton::clicked, this, [this] {
            showFormat();
            emit changed();
        });
    connect(m_form, &QComboBox::currentIndexChanged, this, &ExportChoices::changed);
}

void ExportChoices::offerCutting() {
    for (auto *button : std::as_const(m_cutting)) {
        button->setEnabled(true);
        button->setToolTip(tr("Lines of the selected face or sketch for a laser or a cutter; continues in the next window"));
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

bool ExportChoices::is3mf() const { return m_3mf->isChecked(); }

void ExportChoices::choose(const QString &format) {
    (format == THREE_MF ? m_3mf : format == STL ? m_stl : m_step)->setChecked(true);
    showFormat();
    emit changed();
}

QString ExportChoices::format() const { return isStep() ? m_form->currentData().toString() : is3mf() ? THREE_MF : STL; }

QString ExportChoices::ending() const { return isStep() ? QStringLiteral("step") : is3mf() ? THREE_MF : STL; }

void ExportChoices::addOpenWith(QGridLayout &form, const QString &proposed) {
    m_proposed = proposed;
    m_slicers = new QComboBox;
    nameScreenPart(*m_slicers, QLatin1StringView("DLG-EXPORT-01.E8"), tr("Open with"));
    for (const auto &slicer : slicers::known())
        m_slicers->addItem(slicer.name, slicer.id);
    m_slicers->addItem(tr("Don't open"), QString());
    m_slicers->setCurrentIndex(std::max(0, m_slicers->findData(proposed)));
    m_slicers->setToolTip(tr("The slicer that opens the files on Save and open; a 3MF file is written for it"));
    connect(m_slicers, &QComboBox::currentIndexChanged, this, &ExportChoices::changed);
    auto *row = newFormRow();
    row->addWidget(m_slicers);
    row->addStretch();
    addFormRow(form, tr("Open with"), *m_slicers, row);
}

QString ExportChoices::slicer() const { return m_slicers ? m_slicers->currentData().toString() : QString(); }

QString ExportChoices::fileSlicer() const {
    if (const auto named = slicer(); !named.isEmpty())
        return named;
    return m_proposed.isEmpty() ? slicers::known().first().id : m_proposed;
}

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
    const bool step = isStep(), plates = is3mf();
    const QSignalBlocker noFiles(m_onePerBody), noUnit(m_inches); // one change, and it is told once
    m_form->setVisible(step);
    for (auto *button : std::as_const(m_qualities)) {
        button->setEnabled(!step);
        button->setToolTip(step ? tr("A STEP file has the exact surfaces, not triangles") : QString());
    }
    m_onePerBody->setChecked(step ? m_eachStep : !plates && m_eachStl);
    m_onePerBody->setEnabled(!plates);
    m_onePerBody->setToolTip(plates ? tr("A 3MF file has every body once, on its plate; PrusaSlicer gets one file per plate")
                                    : tr("Off, all bodies go into one file, where they are in the project"));
    (!step && !plates && m_stlInInches ? m_inches : m_millimetres)->setChecked(true);
    for (auto *unit : {m_millimetres, m_inches})
        unit->setEnabled(!step && !plates);
    const auto always = step ? tr("A STEP file is always in millimetres, and says so") : tr("A 3MF file is always in millimetres, and says so");
    m_millimetres->setToolTip(step || plates ? always : QString());
    m_inches->setToolTip(step || plates ? always : tr("An STL file does not say its unit: choose inches only for a program that reads it so"));
    showDistance();
}

void ExportChoices::showDistance() {
    m_tolerance->setText(isStep() ? tr("exact") : tr("%1 mm").arg(m_distances.value(quality())));
    m_tolerance->setToolTip(isStep() ? tr("The surfaces are written as they are")
                                     : tr("The largest distance between the triangles and the shape"));
}
