#include "extrude_panel.h"

#include "interface_scale.h"
#include "parameters.h"
#include "screen_part.h"
#include "theme.h"
#include "value_field.h"

#include <QAbstractItemView>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QToolButton>
#include <QVBoxLayout>

#include <optional>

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

/** A value field with what people call it, for screen readers (A1) and for a parameter made of it. */
ValueField *valueField(Project &project, const QString &label, const QString &kind = u"length"_s) {
    auto *field = new ValueField(project, kind);
    field->setLabel(label);
    field->line()->setAccessibleName(label);
    return field;
}

} // namespace

ExtrudePanel::ExtrudePanel(Project &project, QWidget *parent)
    : QWidget(parent), m_project(project), m_picked(new QLabel), m_problem(new QLabel), m_clear(new QToolButton),
      m_toFaceButton(new QToolButton), m_distance(valueField(project, tr("distance"))), m_distance2(valueField(project, tr("second distance"))),
      m_offset(valueField(project, tr("start offset"))), m_direction(new QComboBox), m_start(new QComboBox), m_operation(new QComboBox),
      m_taper(new QDoubleSpinBox), m_fields(new QWidget) {
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*layout, 8);

    // E1: what is picked, and a cross that clears it.
    m_clear->setText(u"✕"_s);
    m_clear->setAutoRaise(true);
    m_clear->setToolTip(tr("Pick nothing"));
    m_clear->setAccessibleName(tr("Pick nothing"));
    auto *form = new QFormLayout(m_fields);
    form->setContentsMargins(0, 0, 0, 0);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    const auto add = [&](const QString &label, QWidget *field, QWidget *row, QLatin1StringView clause) {
        nameScreenPart(*row, clause, label);
        auto *name = new QLabel(label);
        name->setBuddy(field);
        form->addRow(name, row);
        return row;
    };
    m_picked->setAccessibleName(tr("Profile"));
    add(tr("Profile"), m_clear, rowOf(m_picked, m_clear), QLatin1StringView("SCR-MODEL-05.E1"));
    connect(m_clear, &QToolButton::clicked, this, &ExtrudePanel::clearWanted);

    // E2: the distance, and "To face" beside it.
    m_toFaceButton->setText(tr("To face"));
    m_toFaceButton->setCheckable(true);
    m_toFaceButton->setToolTip(tr("Ends at a face that you click, and follows it when it moves"));
    m_toFaceButton->setAccessibleName(tr("To face"));
    add(tr("Distance"), m_distance->line(), rowOf(m_distance, m_toFaceButton), QLatin1StringView("SCR-MODEL-05.E2"));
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
    m_operation->addItem(tr("New body"), u"new_body"_s);
    m_operation->addItem(tr("Join"), u"join"_s);
    m_operation->addItem(tr("Cut"), u"cut"_s);
    m_operation->addItem(tr("Intersect"), u"intersect"_s);
    m_operation->setAccessibleName(tr("Operation"));
    m_regionRows << add(tr("Operation"), m_operation, rowOf(m_operation), QLatin1StringView("SCR-MODEL-05.E6"));
    // The fields scroll when the window is low, as at 200 % in 1280 x 800; OK and Cancel stay at the bottom.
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

    // E10: OK and Cancel, always at the bottom.
    auto *buttons = new QWidget;
    auto *row = new QHBoxLayout(buttons);
    row->setContentsMargins(0, 0, 0, 0);
    row->addStretch(1);
    auto *cancel = new QPushButton(tr("Cancel"));
    auto *ok = new QPushButton(tr("OK"));
    ok->setDefault(true);
    row->addWidget(cancel);
    row->addWidget(ok);
    nameScreenPart(*buttons, QLatin1StringView("SCR-MODEL-05.E10"), tr("OK and Cancel"));
    ok->setObjectName(u"extrudeOk"_s);
    cancel->setObjectName(u"extrudeCancel"_s);
    layout->addWidget(buttons);
    connect(ok, &QPushButton::clicked, this, &ExtrudePanel::accepted);
    connect(cancel, &QPushButton::clicked, this, &ExtrudePanel::cancelled);

    for (auto *field : {m_distance, m_distance2, m_offset}) {
        connect(field, &ValueField::entered, this, &ExtrudePanel::accepted);
        connect(field->line(), &QLineEdit::textEdited, this, &ExtrudePanel::edited);
    }
    for (QWidget *each : {static_cast<QWidget *>(m_direction), static_cast<QWidget *>(m_start), static_cast<QWidget *>(m_operation),
                          static_cast<QWidget *>(m_taper)})
        each->installEventFilter(this);
    connect(m_operation, &QComboBox::currentIndexChanged, this, &ExtrudePanel::edited);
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
    refuse({});
    showPicked(Kind::Regions, 0);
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
    QJsonObject args{{u"distance"_s, m_distance->formula()}};
    if (m_kind == Kind::Regions) {
        const auto direction = m_direction->currentData().toString();
        // An extrude goes a length; one below 0, such as "-3/8 in" for a cut into the face it is drawn on, goes the other way.
        if (const auto turned = turnedRound(m_distance->formula()); direction == u"one_side" && turned) {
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
    if (!create.isEmpty())
        args.insert(u"create"_s, createArgument(create));
    return args;
}

QString ExtrudePanel::shownDistance() const { return readFormula(m_project, m_distance->formula(), u"length"_s, {}, m_distance->create()).shown; }

void ExtrudePanel::refuse(const QString &reason) {
    m_problem->setText(reason);
    QPalette palette = m_problem->palette();
    palette.setColor(QPalette::WindowText, wrongColour(this->palette()));
    m_problem->setPalette(palette);
    static_cast<QFormLayout *>(m_fields->layout())->setRowVisible(m_problem, !reason.isEmpty());
}

void ExtrudePanel::enter() {
    m_distance->line()->setFocus(Qt::OtherFocusReason);
    m_distance->line()->selectAll();
}

/** Enter in a list or in the taper adds the step, as it does in a value field (I4). */
bool ExtrudePanel::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() == QEvent::KeyPress) {
        const auto key = static_cast<QKeyEvent *>(event)->key();
        if ((key == Qt::Key_Return || key == Qt::Key_Enter) && !(qobject_cast<QComboBox *>(watched) && qobject_cast<QComboBox *>(watched)->view()->isVisible())) {
            emit accepted();
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}
