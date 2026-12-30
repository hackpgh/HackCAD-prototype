#include "drive_box.h"

#include "interface_scale.h"
#include "operation_panel_parts.h"
#include "project.h"
#include "screen_part.h"
#include "sketch_command.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QDial>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>

#include <algorithm>
#include <cmath>
#include <utility>

using namespace Qt::StringLiterals;
using namespace operation_panel;

namespace {

/** The handle has a notch for each degree. */
constexpr int ROUND = 360;
/** How far a joint that slides goes with one turn of the handle, in millimetres and in inches. */
constexpr double SLIDE_MM = 10, SLIDE_INCHES = 0.5, INCH = 25.4;
constexpr double MOST = 1e7;
/** Steps with a key that follow each other within this time are one step of undo, in milliseconds. */
constexpr int TOGETHER = 1000;

} // namespace

DriveBox::DriveBox(const Project &project, QWidget *parent)
    : QWidget(parent), m_project(project), m_motor(new QPushButton), m_run(new QPushButton), m_follow(new QPushButton(tr("Use the speed of the part"))),
      m_speed(new QDoubleSpinBox), m_number(new QDoubleSpinBox), m_fromPart(new QLabel(tr("from the part"))), m_handle(new QDial), m_message(new WrappedLabel),
      m_form(formOf(*this)) {
    m_form->addRow(headingOf(tr("Drive")));
    m_motor->setObjectName(u"driveMotor"_s);
    m_run->setObjectName(u"driveRun"_s);
    m_run->setCheckable(true);
    m_run->setToolTip(tr("Moves the joint at this speed until you stop it or the parts stop it. It ends where it stands then, as one step of undo."));
    m_speed->setObjectName(u"driveSpeed"_s);
    m_speed->setRange(-MOST, MOST);
    m_speed->setKeyboardTracking(false);
    m_speed->setAccessibleName(tr("Speed"));
    m_speed->setToolTip(tr("With a minus sign the motor goes the other way"));
    m_form->addRow(tr("Speed"), rowOf(m_speed, m_fromPart));
    m_form->addRow(m_follow);
    m_form->addRow(rowOf(m_run, m_motor));
    m_handle->setObjectName(u"driveHandle"_s);
    m_handle->setRange(0, ROUND);
    m_handle->setWrapping(true);
    m_handle->setNotchesVisible(true);
    m_handle->setNotchTarget(15);
    m_handle->setPageStep(15);
    m_handle->setAccessibleName(tr("Turn handle"));
    whenScaled(*m_handle, [this] { m_handle->setFixedSize(scaled(56), scaled(56)); });
    m_number->setObjectName(u"driveValue"_s);
    m_number->setRange(-MOST, MOST);
    m_number->setKeyboardTracking(false);
    auto *label = new QLabel(tr("Turn"));
    label->setBuddy(m_number);
    m_form->addRow(label, rowOf(m_number, m_handle));
    m_message->setObjectName(u"driveMessage"_s);
    showsWordsFrom(*m_message, WordsFrom::core); // what stops the parts
    m_form->addRow(m_message);

    connect(m_handle, &QDial::valueChanged, this, &DriveBox::turn);
    connect(m_handle, &QDial::sliderReleased, this, &DriveBox::released);
    connect(m_number, &QDoubleSpinBox::valueChanged, this, [this](double value) {
        if (!m_isShowing)
            emit valueGiven(value * m_unit, newId());
    });
    connect(m_speed, &QDoubleSpinBox::valueChanged, this, [this](double value) {
        if (!m_isShowing)
            emit speedGiven(value * (m_turns ? 1 : m_unit));
    });
    connect(m_follow, &QPushButton::clicked, this, &DriveBox::speedFollows);
    connect(m_motor, &QPushButton::clicked, this, [this] { emit motorWanted(!m_motor->property("isOn").toBool()); });
    connect(m_run, &QPushButton::clicked, this, &DriveBox::runWanted);
    showRunning(false);
}

void DriveBox::load(const MateList::Freedom &way, const LinkList::Motor *motor) {
    const bool isMetric = m_project.units().id == "mm"_L1;
    m_turns = way.turns;
    m_unit = m_turns || isMetric ? 1 : INCH;
    m_perTurn = m_turns ? ROUND : isMetric ? SLIDE_MM : SLIDE_INCHES * INCH;
    const std::pair was(m_isShowing, m_handle->isSliderDown());
    m_isShowing = true;
    m_number->setDecimals(m_turns || isMetric ? 2 : 4);
    m_number->setSuffix(m_turns ? u"°"_s : isMetric ? u" mm"_s : u" in"_s);
    m_number->setAccessibleName(m_turns ? tr("Angle of the joint") : tr("Position of the joint"));
    m_number->setSingleStep(m_turns ? 5 : isMetric ? 1 : 0.125);
    m_handle->setToolTip(m_turns ? tr("Drag it round, or use the arrow keys. It goes round as often as you like, and what is linked goes with it.")
                                 : tr("Drag it round, or use the arrow keys: one turn moves the part %1. What is linked goes with it.")
                                       .arg(isMetric ? u"10 mm"_s : u"1/2 in"_s));
    for (auto *part : {static_cast<QWidget *>(m_speed->parentWidget()), static_cast<QWidget *>(m_run)})
        part->setVisible(motor);
    m_form->setRowVisible(m_speed->parentWidget(), motor);
    m_form->setRowVisible(m_follow, motor && motor->isStated && motor->isTyped);
    m_motor->setProperty("isOn", motor != nullptr);
    m_motor->setText(motor ? tr("Delete motor") : tr("Add a motor"));
    m_motor->setToolTip(motor ? QString() : tr("Gives this joint a motor with a speed, so that you can run it"));
    if (motor) {
        m_speed->setDecimals(m_turns || isMetric ? 2 : 3);
        m_speed->setSuffix(m_turns ? tr(" rpm") : isMetric ? tr(" mm/s") : tr(" in/s"));
        m_speed->setValue(motor->speed / (m_turns ? 1 : m_unit));
        m_fromPart->setVisible(motor->isStated && !motor->isTyped);
    }
    m_isShowing = was.first;
    showValue(way.value, {});
}

void DriveBox::showValue(double value, const QString &why) {
    m_isShowing = true;
    m_value = value;
    m_number->setValue(value / m_unit);
    if (!m_handle->isSliderDown()) {
        const double turned = value / m_perTurn;
        m_angle = static_cast<int>(std::lround((turned - std::floor(turned)) * ROUND)) % ROUND;
        m_handle->setValue(m_angle);
        m_wanted = value;
    } else if (!why.isEmpty()) {
        m_wanted = value; // turned back, it moves again at once
    }
    m_message->showText(why);
    m_form->setRowVisible(m_message, !why.isEmpty());
    m_isShowing = false;
}

void DriveBox::showRunning(bool isRunning) {
    m_run->setChecked(isRunning);
    m_run->setText(isRunning ? tr("Stop") : tr("Run"));
    m_handle->setEnabled(!isRunning);
    m_number->setEnabled(!isRunning);
    for (auto *part : {static_cast<QWidget *>(m_speed), static_cast<QWidget *>(m_motor), static_cast<QWidget *>(m_follow)})
        part->setEnabled(!isRunning);
}

QString DriveBox::message() const { return m_message->text(); }

/** The shorter way round from the last notch, so that it goes on past the top. */
void DriveBox::turn(int to) {
    if (m_isShowing)
        return;
    int by = (to - std::exchange(m_angle, to)) % ROUND;
    if (by > ROUND / 2)
        by -= ROUND;
    else if (by <= -ROUND / 2)
        by += ROUND;
    if (by == 0)
        return;
    m_wanted += by * m_perTurn / ROUND;
    if (m_handle->isSliderDown()) {
        emit dragged(m_wanted);
        return;
    }
    if (m_group.isEmpty() || m_since.elapsed() > TOGETHER)
        m_group = newId();
    m_since.start();
    emit valueGiven(m_wanted, m_group);
}
