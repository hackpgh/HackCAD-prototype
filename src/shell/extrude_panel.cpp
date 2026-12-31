#include "extrude_panel.h"

#include "operation_panel_parts.h"
#include "parameters.h"
#include "screen_part.h"
#include "step_edit.h"
#include "value_field.h"

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFormLayout>
#include <QJsonArray>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QToolButton>
#include <QVBoxLayout>

#include <cmath>
#include <optional>
#include <utility>

namespace {

using Qt::StringLiterals::operator""_s;
using namespace operation_panel;

/** A value field with what people call it, for screen readers (A1) and for a parameter made of it. */
ValueField *valueField(Project &project, const QString &label, const QString &kind = u"length"_s) {
    auto *field = new ValueField(project, kind);
    field->setLabel(label);
    field->line()->setAccessibleName(label);
    return field;
}

} // namespace

ExtrudePanel::ExtrudePanel(Project &project, QWidget *parent)
    : ToolPanel(parent), m_project(project), m_picked(new QLabel), m_problem(new QLabel), m_clear(crossOf(tr("Pick nothing"))),
      m_toFaceButton(new QToolButton), m_distance(valueField(project, tr("distance"))), m_distance2(valueField(project, tr("second distance"))),
      m_offset(valueField(project, tr("start offset"))), m_direction(new QComboBox), m_start(new QComboBox), m_operation(new QComboBox),
      m_holds(new QComboBox), m_socketFit(new QComboBox), m_taper(new QDoubleSpinBox), m_fields(new QWidget) {
    auto *layout = panelLayout(*this);

    auto *form = formOf(*m_fields);
    const auto add = [&](const QString &label, QWidget *field, QWidget *row, QLatin1StringView clause) {
        return addNamedRow(*form, label, field, row, clause);
    };

    // E1: what is picked, and a cross that clears it.
    m_picked->setAccessibleName(tr("Profile"));
    add(tr("Profile"), m_clear, rowOf(m_picked, m_clear), QLatin1StringView("SCR-MODEL-05.E1"));
    connect(m_clear, &QToolButton::clicked, this, &ExtrudePanel::clearWanted);

    // E2: the distance, and "To face" beside it.
    m_toFaceButton->setText(tr("To face"));
    m_toFaceButton->setCheckable(true);
    m_toFaceButton->setToolTip(tr("Ends at a face that you click, and follows it when it moves"));
    m_toFaceButton->setAccessibleName(tr("To face"));
    m_distanceRow = add(tr("Distance"), m_distance->line(), rowOf(m_distance, m_toFaceButton), QLatin1StringView("SCR-MODEL-05.E2"));
    m_problem->setWordWrap(true);
    m_problem->setObjectName(u"extrudeProblem"_s);
    m_problem->hide();
    form->addRow(m_problem);
    connect(m_toFaceButton, &QToolButton::toggled, this, [this](bool on) {
        if (!on)
            m_toFace = {};
        m_distance->setEnabled(!on);
        emit edited();
    });

    // E3: one side, symmetric or two distances; the last has a second field.
    m_direction->addItem(tr("One side"), u"one_side"_s);
    m_direction->addItem(tr("Symmetric"), u"symmetric"_s);
    m_direction->addItem(tr("Two distances"), u"two_distances"_s);
    m_direction->setAccessibleName(tr("Direction"));
    m_regionRows << add(tr("Direction"), m_direction, rowOf(m_direction), QLatin1StringView("SCR-MODEL-05.E3"));
    m_secondRow = rowOf(m_distance2);
    m_secondRow->setObjectName(u"secondDistance"_s);
    auto *second = new QLabel(tr("Second"));
    second->setBuddy(m_distance2->line());
    form->addRow(second, m_secondRow);
    connect(m_direction, &QComboBox::currentIndexChanged, this, [this] {
        showRows();
        emit edited();
    });

    // E4: on the sketch, or so far from it.
    m_start->addItem(tr("On the sketch"));
    m_start->addItem(tr("Offset"));
    m_start->setAccessibleName(tr("Start"));
    m_regionRows << add(tr("Start"), m_start, rowOf(m_start), QLatin1StringView("SCR-MODEL-05.E4"));
    m_offsetRow = rowOf(m_offset);
    m_offsetRow->setObjectName(u"startOffset"_s);
    auto *offset = new QLabel(tr("Offset"));
    offset->setBuddy(m_offset->line());
    form->addRow(offset, m_offsetRow);
    connect(m_start, &QComboBox::currentIndexChanged, this, [this] {
        showRows();
        emit edited();
    });

    // E5: the taper, + leans the sides in.
    m_taper->setRange(-45, 45);
    m_taper->setDecimals(1);
    m_taper->setSuffix(u"°"_s);
    m_taper->setAccessibleName(tr("Taper in degrees"));
    m_taper->setToolTip(tr("Above 0 the sides lean in, below 0 they lean out"));
    m_regionRows << add(tr("Taper"), m_taper, rowOf(m_taper), QLatin1StringView("SCR-MODEL-05.E5"));

    // E6: what it does to the body it touches.
    fillOperations(*m_operation);
    m_regionRows << add(tr("Operation"), m_operation, rowOf(m_operation), QLatin1StringView("SCR-MODEL-05.E6"));
    // E7: a socket on a picked face, which holds a part with a fit; none by default. The distance is then its depth.
    m_holds->setAccessibleName(tr("Part it holds"));
    m_holds->setToolTip(tr("Makes the face a socket shaped to hold this part, with the gap of the fit round it"));
    m_holdsRow = add(tr("Part it holds"), m_holds, rowOf(m_holds), QLatin1StringView("SCR-MODEL-05.E7"));
    for (const auto &[fit, label] : {std::pair{"clearance", tr("Clearance · Falls in freely")}, std::pair{"running", tr("Running · Turns or slides")},
                                     std::pair{"slip", tr("Slip · Slides in by hand")}, std::pair{"press", tr("Press · Pressed in, holds")}})
        m_socketFit->addItem(label, QString::fromLatin1(fit));
    m_socketFit->setAccessibleName(tr("Fit of the socket"));
    form->addRow(tr("Fit"), m_socketFitRow = rowOf(m_socketFit));
    connect(m_holds, &QComboBox::currentIndexChanged, this, [this] {
        showRows();
        emit edited();
    });
    connect(m_socketFit, &QComboBox::currentIndexChanged, this, &ExtrudePanel::edited);
    // The fields scroll when the window is low, as at 200 % in 1280 x 800; OK and Cancel stay at the bottom.
    addScrolled(*layout, m_fields);

    // E10: OK and Cancel, always at the bottom.
    const auto buttons = addOkCancel(*layout, QLatin1StringView("extrude"));
    nameScreenPart(*buttons.row, QLatin1StringView("SCR-MODEL-05.E10"), tr("OK and Cancel"));
    connect(buttons.ok, &QPushButton::clicked, this, &ExtrudePanel::accepted);
    connect(buttons.cancel, &QPushButton::clicked, this, &ExtrudePanel::cancelled);

    connect(m_distance->line(), &QLineEdit::textEdited, this, &ExtrudePanel::distanceTyped);
    for (auto *field : {m_distance, m_distance2, m_offset}) {
        connect(field, &ValueField::entered, this, &ExtrudePanel::accepted);
        connect(field->line(), &QLineEdit::textEdited, this, &ExtrudePanel::edited);
    }
    for (QWidget *each : {static_cast<QWidget *>(m_direction), static_cast<QWidget *>(m_start), static_cast<QWidget *>(m_operation),
                          static_cast<QWidget *>(m_taper), static_cast<QWidget *>(m_holds), static_cast<QWidget *>(m_socketFit)})
        each->installEventFilter(this);
    connect(m_operation, &QComboBox::currentIndexChanged, this, &ExtrudePanel::edited);
    connect(m_operation, &QComboBox::activated, this, [this] { m_operationChosen = true; });
    connect(m_taper, &QDoubleSpinBox::valueChanged, this, &ExtrudePanel::edited);
    setTabOrder(m_distance->line(), m_toFaceButton);
    reset();
}

void ExtrudePanel::reset() {
    m_toFace = {};
    m_toFaceButton->setChecked(false);
    m_distance->setEnabled(true);
    for (auto *field : {m_distance, m_distance2})
        field->setFormula(u"10"_s);
    m_offset->setFormula(u"0"_s);
    m_direction->setCurrentIndex(0);
    m_start->setCurrentIndex(0);
    m_taper->setValue(0);
    m_operation->setCurrentIndex(0);
    m_operationChosen = false;
    {
        const QSignalBlocker quiet(m_holds); // filled again with the bodies of now when faces are picked
        m_holds->clear();
    }
    m_socketFit->setCurrentIndex(m_socketFit->findData(u"slip"_s));
    refuse({});
    showPicked(Kind::Regions, 0);
}

void ExtrudePanel::load(const QJsonObject &settings, const QJsonObject &formulas) {
    reset();
    auto distance = settingText(m_project, settings, formulas, u"distance"_s);
    if (settings[u"reverse"_s].toBool()) // the other way: below 0, as it was typed
        distance = formulas.contains(u"distance"_s) ? u"-(%1)"_s.arg(distance) : u"-"_s + distance;
    m_distance->setFormula(distance);
    if (const auto index = m_direction->findData(settings[u"direction"_s].toString()); index >= 0)
        m_direction->setCurrentIndex(index);
    if (settings.contains(u"distance2"_s))
        m_distance2->setFormula(settingText(m_project, settings, formulas, u"distance2"_s));
    if (settings.contains(u"offset"_s)) {
        m_start->setCurrentIndex(1);
        m_offset->setFormula(settingText(m_project, settings, formulas, u"offset"_s));
    }
    m_taper->setValue(settings[u"taper"_s].toDouble());
    if (settings.contains(u"operation"_s)) {
        setOperation(settings[u"operation"_s].toString());
        m_operationChosen = true; // as it was chosen: a drag of the arrow leaves it
    }
    setToFace(settings[u"toFace"_s].toObject());
    showRows();
}

void ExtrudePanel::showPicked(Kind kind, int count) {
    m_kind = kind;
    m_count = count;
    // There are no translations, so "%n face(s)" would be shown as it stands.
    if (kind == Kind::Faces)
        m_picked->setText(count == 1 ? tr("1 face") : tr("%1 faces").arg(count));
    else
        m_picked->setText(count == 1 ? tr("1 region") : tr("%1 regions").arg(count));
    showRows();
}

void ExtrudePanel::showRows() {
    m_fields->setVisible(m_count > 0);
    const bool regions = m_kind == Kind::Regions;
    auto *form = static_cast<QFormLayout *>(m_fields->layout());
    if (!regions && m_holds->count() == 0)
        fillHolds();
    // E7: one face can become a socket; its depth is the distance.
    const bool socket = !regions && m_count == 1;
    form->setRowVisible(m_holdsRow, socket);
    form->setRowVisible(m_socketFitRow, socket && !holds().isEmpty());
    if (auto *label = qobject_cast<QLabel *>(form->labelForField(m_distanceRow)))
        label->setText(socket && !holds().isEmpty() ? tr("Depth") : tr("Distance"));
    for (auto *row : m_regionRows)
        form->setRowVisible(row, regions);
    form->setRowVisible(m_secondRow, regions && m_direction->currentData().toString() == u"two_distances");
    form->setRowVisible(m_offsetRow, regions && m_start->currentIndex() == 1);
    m_toFaceButton->setVisible(regions);
}

void ExtrudePanel::setToFace(const QJsonObject &face) {
    m_toFace = face;
    m_toFaceButton->setText(face.isEmpty() ? tr("To face") : tr("To face ✓"));
    emit edited();
}

bool ExtrudePanel::wantsFace() const { return m_kind == Kind::Regions && m_toFaceButton->isChecked() && m_toFace.isEmpty(); }

bool ExtrudePanel::read() {
    QList<ValueField *> fields{m_distance};
    if (m_kind == Kind::Regions) {
        if (m_direction->currentData().toString() == u"two_distances")
            fields << m_distance2;
        if (m_start->currentIndex() == 1)
            fields << m_offset;
    }
    for (auto *field : fields)
        if (field->isEdited() && !field->enter()) {
            field->line()->setFocus();
            return false;
        }
    return true;
}

/** The formula of the same length the other way, when a formula has a value below 0; nothing otherwise. */
std::optional<QString> ExtrudePanel::turnedRound(const QString &formula) const {
    const auto shown = readFormula(m_project, formula, u"length"_s, {}, m_distance->create()).shown;
    if (!shown.startsWith(u'-') && !shown.startsWith(u'\u2212'))
        return std::nullopt;
    auto text = formula.trimmed();
    if (text.startsWith(u'='))
        text = text.mid(1).trimmed();
    if (text.startsWith(u'-') || text.startsWith(u'\u2212')) { // "-3/8 in" becomes "3/8 in", when that is all the minus was for
        const auto rest = text.mid(1).trimmed();
        if (readFormula(m_project, rest, u"length"_s, {}, m_distance->create()).shown == shown.mid(1))
            return rest;
    }
    return u"-(%1)"_s.arg(text);
}

QJsonObject ExtrudePanel::arguments() const {
    QList<NewParameter> create = m_distance->create();
    const auto distance = m_distance->liveFormula();
    QJsonObject args{{u"distance"_s, distance}};
    if (m_kind == Kind::Regions) {
        const auto direction = m_direction->currentData().toString();
        // An extrude goes a length; one below 0, such as "-3/8 in" for a cut into the face it is drawn on, goes the other way.
        if (const auto turned = turnedRound(distance); direction == u"one_side" && turned) {
            args.insert(u"distance"_s, *turned);
            args.insert(u"reverse"_s, true);
        }
        if (direction != u"one_side")
            args.insert(u"direction"_s, direction);
        if (direction == u"two_distances") {
            args.insert(u"distance2"_s, m_distance2->formula());
            create << m_distance2->create();
        }
        if (m_start->currentIndex() == 1) {
            args.insert(u"offset"_s, m_offset->formula());
            create << m_offset->create();
        }
        if (m_taper->value() != 0)
            args.insert(u"taper"_s, m_taper->value());
        if (const auto operation = m_operation->currentData().toString(); operation != u"new_body")
            args.insert(u"operation"_s, operation);
        if (!m_toFace.isEmpty())
            args.insert(u"toFace"_s, m_toFace);
    }
    if (const auto held = holds(); !held.isEmpty()) // E7: the distance is the depth of the socket
        args = QJsonObject{{u"depth"_s, distance}, {u"holds"_s, held}, {u"fit"_s, socketFit()}};
    if (!create.isEmpty())
        args.insert(u"create"_s, createArgument(create));
    return args;
}

QString ExtrudePanel::shownDistance() const {
    return readFormula(m_project, m_distance->liveFormula(), u"length"_s, {}, m_distance->create()).shown;
}

std::optional<double> ExtrudePanel::distanceInMm() const {
    if (!m_toFace.isEmpty())
        return std::nullopt;
    auto shown = shownDistance();
    shown.replace(u'\u2212', u'-');
    return m_project.readLength(shown);
}

void ExtrudePanel::setDistance(double millimetres) {
    const auto shown = m_project.show(std::abs(millimetres)).text;
    m_distance->setFormula(millimetres < 0 ? u"-"_s + shown : shown);
    if (m_distance->line()->hasFocus())
        m_distance->line()->selectAll(); // typing replaces it still (I2)
}

bool ExtrudePanel::goesOneSide() const { return m_kind == Kind::Regions && m_direction->currentData().toString() == u"one_side"; }

/** None, then the bodies of the project by the names of the steps that made them (E7). */
void ExtrudePanel::fillHolds() {
    const QSignalBlocker quiet(m_holds);
    m_holds->clear();
    m_holds->addItem(tr("None"), QString());
    for (const auto &part : m_project.parts())
        for (const auto &feature : part.features)
            if (m_project.bodies().contains(feature.id))
                m_holds->addItem(u"%1 · %2"_s.arg(feature.name, part.name), feature.id);
}

QString ExtrudePanel::holds() const { return m_kind == Kind::Faces && m_count == 1 ? m_holds->currentData().toString() : QString(); }

void ExtrudePanel::setHolds(const QString &body) {
    if (m_holds->count() == 0)
        fillHolds();
    if (const auto index = m_holds->findData(body); index >= 0)
        m_holds->setCurrentIndex(index);
}

QString ExtrudePanel::socketFit() const { return m_socketFit->currentData().toString(); }

QString ExtrudePanel::operation() const { return m_operation->currentData().toString(); }

void ExtrudePanel::setOperation(const QString &operation) {
    if (const auto index = m_operation->findData(operation); index >= 0)
        m_operation->setCurrentIndex(index);
}

void ExtrudePanel::refuse(const QString &reason) {
    showProblem(*m_problem, *this, *static_cast<QFormLayout *>(m_fields->layout()), reason);
}

void ExtrudePanel::enter() {
    m_distance->line()->setFocus(Qt::OtherFocusReason);
    m_distance->line()->selectAll();
}

/** Enter in a list or in the taper adds the step, as it does in a value field (I4). */
bool ExtrudePanel::eventFilter(QObject *watched, QEvent *event) {
    if (isEnter(watched, event)) {
        emit accepted();
        return true;
    }
    return QWidget::eventFilter(watched, event);
}
