#include "place_fields.h"

#include "length_field.h"
#include "operation_panel_parts.h"

#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>

using namespace Qt::StringLiterals;

PlaceFields::PlaceFields(Project &project, QObject *parent)
    : QObject(parent), m_right(new LengthField(project)), m_up(new LengthField(project)),
      m_middle(operation_panel::crossOf(tr("Put it back in the middle"))), m_angle(new QDoubleSpinBox) {
    m_right->setAccessibleName(tr("To the right of the middle"));
    m_up->setAccessibleName(tr("Up from the middle"));
    for (auto *field : {m_right, m_up}) {
        field->setToolTip(field->accessibleName() + u"\n"_s + tr("Or drag it on the part"));
        connect(field, &LengthField::lengthChanged, this, &PlaceFields::changed);
    }
    m_angle->setAccessibleName(tr("Angle"));
    m_angle->setRange(-360, 360);
    m_angle->setDecimals(1);
    m_angle->setSingleStep(15);
    m_angle->setSuffix(u"°"_s);
    connect(m_angle, &QDoubleSpinBox::valueChanged, this, &PlaceFields::changed);
    connect(m_middle, &QToolButton::clicked, this, [this] { setPosition({}); });
}

void PlaceFields::addTo(QFormLayout &form) {
    m_form = &form;
    m_row = new QWidget;
    auto *row = new QHBoxLayout(m_row);
    row->setContentsMargins(0, 0, 0, 0);
    row->addWidget(m_right);
    row->addWidget(m_up);
    row->addWidget(m_middle);
    const auto add = [&](const QString &name, QWidget *field, QWidget *whole) {
        auto *label = new QLabel(name);
        label->setBuddy(field);
        form.addRow(label, whole);
    };
    add(tr("Position"), m_right, m_row);
    add(tr("Angle"), m_angle, m_angle);
}

void PlaceFields::show(bool position, bool angle) {
    m_form->setRowVisible(m_row, position);
    m_form->setRowVisible(m_angle, angle);
}

void PlaceFields::load(const QJsonObject &settings) {
    m_filling = true;
    m_right->setLength(settings["x"_L1].toDouble());
    m_up->setLength(settings["y"_L1].toDouble());
    m_angle->setValue(settings["angle"_L1].toDouble());
    m_filling = false;
}

void PlaceFields::addArguments(QJsonObject &args) const {
    const auto add = [&](QLatin1StringView name, double value) {
        if (value != 0)
            args.insert(name, value);
    };
    add("x"_L1, m_right->length());
    add("y"_L1, m_up->length());
    add("angle"_L1, m_angle->value());
}

QPointF PlaceFields::position() const { return {m_right->length(), m_up->length()}; }

void PlaceFields::setPosition(const QPointF &at) {
    m_right->setLength(at.x());
    m_up->setLength(at.y());
    changed();
}

void PlaceFields::read() {
    m_right->read();
    m_up->read();
}

void PlaceFields::changed() {
    if (!m_filling)
        emit edited();
}
