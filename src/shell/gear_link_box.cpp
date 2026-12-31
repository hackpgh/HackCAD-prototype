#include "gear_link_box.h"

#include "gear_drive.h"
#include "interface_scale.h"
#include "project.h"
#include "rebuild_state.h"
#include "screen_part.h"
#include "translations.h"
#include "wrapped_label.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QVBoxLayout>

#include <utility>

using namespace Qt::StringLiterals;

GearLinkBox::GearLinkBox(Project &project)
    : m_check(new QPushButton(tr("Check mesh"))), m_change(new QPushButton(tr("Change the gears"))), m_drive(new QPushButton(tr("Drive a gear"))), m_sign(new QLabel),
      m_said(new WrappedLabel), m_menu(new QMenu(this)), m_reader(project, u"mesh_check"_s, [this](const QJsonObject &result) {
          m_result = result;
          show();
      }) {
    auto *box = new QVBoxLayout(this);
    box->setContentsMargins(0, 0, 0, 0);
    auto *buttons = new QHBoxLayout;
    buttons->addWidget(m_check);
    buttons->addWidget(m_change);
    buttons->addStretch();
    box->addLayout(buttons);
    auto *result = new QHBoxLayout;
    result->addWidget(m_sign);
    result->addWidget(m_said, 1);
    box->addLayout(result);
    box->addWidget(m_drive, 0, Qt::AlignLeft);
    m_check->setObjectName(u"gearCheck"_s);
    m_check->setToolTip(tr("Turns the gears once round, step by step, and looks for teeth that run into each other or lose contact"));
    m_change->setObjectName(u"gearChange"_s);
    m_change->setToolTip(tr("Changes the ratio, the tooth size or the number of teeth of these gears"));
    m_drive->setToolTip(tr("Puts a motor of the library under one of the gears"));
    m_drive->setMenu(m_menu);
    m_said->setObjectName(u"gearCheckSaid"_s);
    showsWordsFrom(*m_said, WordsFrom::core); // what the check found
    nameScreenPart(*this, "SCR-MOTION-02.E6"_L1, tr("Gear pair"));
    nameScreenPart(*m_drive, "SCR-MOTION-02.E7"_L1, m_drive->text());
    connect(m_check, &QPushButton::clicked, this, &GearLinkBox::check);
    connect(m_change, &QPushButton::clicked, this, [this] { emit changeWanted(m_link.id); });
    connect(m_menu, &QMenu::aboutToShow, this, [this] {
        m_menu->clear();
        if (!m_link.gears || !m_motors)
            return;
        for (const auto &[words, mate] : {std::pair(tr("The small gear"), m_link.gears->pinionJoint), std::pair(tr("The large gear"), m_link.gears->gearJoint)})
            m_motors->fill(*m_menu->addMenu(words), mate);
    });
    m_drive->hide();
    hide();
}

void GearLinkBox::setMotors(GearDrive &motors) {
    m_motors = &motors;
    m_drive->show();
}

void GearLinkBox::load(const LinkList::Link &link) {
    if (link.id != m_link.id) {
        m_reader.cancel();
        m_result = {};
    }
    m_link = link;
    setVisible(link.gears.has_value());
    show();
}

void GearLinkBox::check() {
    m_result = {};
    if (!m_reader.read({{"link"_L1, m_link.id}}))
        m_result = {{"state"_L1, "later"_L1}};
    show();
}

void GearLinkBox::show() {
    const auto state = m_result["state"_L1].toString();
    const bool isOld = m_link.gears && !state.isEmpty() && state != "later"_L1 && m_result["key"_L1].toString() != m_link.gears->meshKey;
    if (m_reader.isRunning())
        m_text = tr("Checking a full turn…");
    else if (state == "later"_L1)
        m_text = tr("The project is being worked out. Check again in a moment.");
    else if (isOld)
        m_text = tr("The gears changed since the last check. Check again.");
    else
        m_text = m_result["said"_L1].toString();
    const bool hasSign = !isOld && !m_reader.isRunning() && !state.isEmpty() && state != "later"_L1;
    m_sign->setVisible(hasSign);
    if (hasSign) {
        if (state == "free"_L1)
            m_sign->setText(u"✓"_s);
        else
            m_sign->setPixmap(markIcon(StepMark::Kind::Check).pixmap(scaled(QSize(18, 18)), devicePixelRatioF()));
        m_sign->setAccessibleName(state == "free"_L1 ? tr("Good") : tr("Look at this"));
    }
    m_said->showText(m_text);
    m_check->setEnabled(!m_reader.isRunning());
}
