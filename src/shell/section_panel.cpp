#include "section_panel.h"

#include "interface_scale.h"
#include "length_field.h"
#include "operation_panel_parts.h"
#include "project.h"
#include "screen_part.h"
#include "theme.h"

#include <QEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPalette>
#include <QPushButton>
#include <QVBoxLayout>

#include <array>
#include <cstddef>

using Qt::StringLiterals::operator""_s;

SectionPanel::SectionPanel(Project &project, QWidget *parent) : QWidget(parent), m_project(project), m_offset(new LengthField(project)), m_say(new QLabel) {
    auto *layout = operation_panel::panelLayout(*this);
    auto *fields = new QWidget; // they scroll when the window is low; Close section and Done stay at the bottom
    auto *column = new QVBoxLayout(fields);
    column->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*column, 12);

    auto *planes = new QWidget;
    auto *grid = new QGridLayout(planes);
    grid->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*grid, 6);
    grid->addWidget(new QLabel(tr("Plane")), 0, 0, 1, 2);
    const std::array names{tr("Front"), tr("Top"), tr("Right"), tr("Pick a face")};
    const std::array tips{tr("Cut along a plane that faces the front"), tr("Cut along a level plane"), tr("Cut along a plane that faces the right"),
                          tr("Cut along a flat face of the model")};
    for (std::size_t i = 0; i < m_planes.size(); ++i) {
        auto *button = m_planes[i] = new QPushButton(names[i]);
        button->setObjectName(u"sectionPlane%1"_s.arg(i + 1));
        button->setCheckable(true);
        button->setToolTip(tips[i]);
        grid->addWidget(button, int(i / 2) + 1, int(i % 2));
        connect(button, &QPushButton::clicked, this, [this, i] {
            const auto shown = m_shown;
            show(shown); // a click on the chosen one leaves it chosen
            emit planeChosen(Plane(i));
        });
    }
    nameScreenPart(*planes, QLatin1StringView("SCR-SHELL-07.E1"), tr("Plane"));
    column->addWidget(planes);

    auto *offset = new QWidget;
    auto *offsetRow = new QHBoxLayout(offset);
    offsetRow->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(*offsetRow, 8);
    auto *label = new QLabel(tr("Offset"));
    label->setBuddy(m_offset);
    offsetRow->addWidget(label);
    offsetRow->addWidget(m_offset, 1);
    nameScreenPart(*m_offset, QLatin1StringView("SCR-SHELL-07.E3"), tr("Offset"));
    m_offset->installEventFilter(this);
    connect(m_offset, &LengthField::lengthChanged, this, &SectionPanel::offsetChanged);
    column->addWidget(offset);

    auto *flip = new QPushButton(tr("Flip"));
    flip->setToolTip(tr("Show the other half"));
    nameScreenPart(*flip, QLatin1StringView("SCR-SHELL-07.E4"), tr("Flip"));
    connect(flip, &QPushButton::clicked, this, &SectionPanel::flipped);
    auto *flipRow = new QHBoxLayout;
    flipRow->addWidget(flip);
    flipRow->addStretch(1);
    column->addLayout(flipRow);

    m_say->setObjectName(u"sectionSay"_s);
    m_say->setWordWrap(true);
    column->addWidget(m_say);
    operation_panel::addScrolled(*layout, fields);

    auto *buttons = new QWidget;
    auto *row = new QHBoxLayout(buttons);
    row->setContentsMargins(0, 0, 0, 0);
    row->addStretch(1);
    auto *close = new QPushButton(tr("Close section"));
    close->setObjectName(u"sectionClose"_s);
    close->setToolTip(tr("Show the whole model again · Esc"));
    auto *done = new QPushButton(tr("Done"));
    done->setObjectName(u"sectionDone"_s);
    done->setToolTip(tr("Keep the section and close this panel"));
    done->setDefault(true);
    row->addWidget(close);
    row->addWidget(done);
    nameScreenPart(*buttons, QLatin1StringView("SCR-SHELL-07.E5"), tr("Close section and Done"));
    layout->addWidget(buttons);
    connect(close, &QPushButton::clicked, this, &SectionPanel::closed);
    connect(done, &QPushButton::clicked, this, &SectionPanel::done);
    show(Shown{});
}

void SectionPanel::show(const Shown &shown) {
    m_shown = shown;
    for (std::size_t i = 0; i < m_planes.size(); ++i)
        m_planes[i]->setChecked(Plane(i) == shown.plane);
    if (m_offset->length() != shown.offset)
        m_offset->setLength(shown.offset);
    m_say->setText(shown.say);
    m_say->setVisible(!shown.say.isEmpty());
    auto colours = palette();
    if (shown.isWrong)
        colours.setColor(QPalette::WindowText, wrongColour(colours));
    m_say->setPalette(colours);
}

void SectionPanel::startTyping() {
    m_offset->setFocus(Qt::OtherFocusReason);
    m_offset->selectAll();
}

/** The arrow keys change the offset by 1 mm or 1/16 in (A1), from what was typed so far. */
bool SectionPanel::eventFilter(QObject *watched, QEvent *event) {
    if (watched != m_offset || event->type() != QEvent::KeyPress)
        return QWidget::eventFilter(watched, event);
    const auto &key = static_cast<QKeyEvent &>(*event);
    if ((key.key() != Qt::Key_Up && key.key() != Qt::Key_Down) || (key.modifiers() & ~Qt::KeypadModifier))
        return false;
    m_offset->read();
    if (!m_offset->problem().isEmpty())
        return true;
    const double step = m_project.units().id == u"mm"_s ? 1 : 25.4 / 16;
    m_offset->setLength(m_offset->length() + (key.key() == Qt::Key_Up ? step : -step));
    emit offsetChanged(m_offset->length());
    return true;
}
